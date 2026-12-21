// Event-driven integration. Private message-only endpoint per participating UI
// thread. Native callbacks invalidate and may fit one proven target early; no global hooks.
using tv3events::Event;
using NativeEvents = tv3events::native::NativeElementEvents;
constexpr UINT kUpdate = WM_APP + 0x391;
constexpr UINT kCleanup = WM_APP + 0x392;
constexpr UINT kShow = WM_APP + 0x393;
constexpr UINT_PTR kRetry = 1;
static constexpr wchar_t endpointClass[] = L"Windhawk_BetterVirtualDesktopNames_3011";
static HINSTANCE endpointInstance = nullptr;
static ATOM endpointAtom = 0;
static std::atomic<bool> stopping{false};
static std::atomic<bool> nativeReady{false};
static std::atomic<bool> scrollEnabled{false};
static std::atomic<unsigned> generation{1}, discovered{0}, appliedErrors{0}, rootHits{0}, rootTraces{0}, wakeTraces{0}, scrollTraces{0}, scrollMoveTraces{0};
static std::atomic<ULONGLONG> sessionUntil{0};
static std::atomic<unsigned> sessionEpoch{0};
static std::atomic<ULONGLONG> lastBegin{0};
static thread_local bool inside = false;
static tv3hardening::WorkGate workGate;
struct Guard {
    bool acquired = false;
    Guard() noexcept : acquired(!inside && workGate.Enter()) {
        if (acquired) inside = true;
    }
    ~Guard() { if (acquired) { inside = false; workGate.Leave(); } }
    explicit operator bool() const noexcept { return acquired; }
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
};
// Root layout notifications are scoped to a proven Task View root. LayoutUpdated
// can be raised for the whole XAML tree; coalesce and inspect only that root.
static void TryEarlyOwnerPass(HWND hwnd, void* rootId) noexcept;
struct RootSignal {
    tv3events::native::OwnerThread owner;
    HWND window;
    void* const rootId;
    const std::atomic<bool>& deliveryStopped;
    ULONGLONG lastEarly = 0, materializeUntil = 0;
    bool pending = false, urgent = false, stopped = false, unloaded = false, listActive = false;
    RootSignal(HWND hwnd, void* id, const std::atomic<bool>& stopped)
        : window(hwnd), rootId(id), deliveryStopped(stopped) {}
    void Notify(int lifecycle = 0) noexcept {
        if (deliveryStopped.load() || !owner.Owns(window) || stopped || stopping.load()) return;
        const auto now = GetTickCount64();
        if (!lifecycle && !tv3eventpolicy::AllowRootLayout(listActive, now, materializeUntil)) return;
        if (lifecycle == 2) materializeUntil = tv3eventpolicy::ContainerMaterializationUntil(now);
        if (lifecycle == 3) listActive = false;
        if (lifecycle == 1 || lifecycle == -1) {
            unloaded = lifecycle < 0;
            if (unloaded) listActive = false;
            if (rootTraces.fetch_add(1) < 96)
                Wh_Log(L"ROOT_LIFECYCLE owner=%lu event=%ls", GetCurrentThreadId(), unloaded ? L"unloaded" : L"loaded");
        }
        const bool fresh = !pending;
        if (fresh) pending = PostMessageW(window, kUpdate, 0, 0) != FALSE;
        if (lifecycle > 0) urgent = true; // never mark an undelivered post as pending
        // A proven root's Loaded or coalesced LayoutUpdated is an early
        // discovery opportunity for newly materialized cards. No global walk
        // or teardown inside the callback; the private endpoint is fallback.
        if (!unloaded && lifecycle != 3 && (lifecycle == 1 || (fresh && now - lastEarly >= 16))) {
            lastEarly = now; TryEarlyOwnerPass(window, rootId);
        }
    }
};
struct RootWatch {
    WeakTarget source;
    bool attached = false;
    std::shared_ptr<RootSignal> signal;
    tv3events::CallbackWitness<3> witness;
    std::array<std::optional<winrt::event_token>, 3> tokens{};
    tv3events::native::NativeListEvents listEvents;
    RootWatch(x::FrameworkElement const& root, HWND hwnd, const std::atomic<bool>& stopped)
        : source(root),
          signal(std::make_shared<RootSignal>(hwnd, winrt::get_abi(root.as<f::IUnknown>()), stopped)) {}
    bool Attach() noexcept {
        try {
            auto root = source.get();
            if (!root) return false;
            auto state = signal;
            auto a = witness.New(0);
            tokens[0] = root.LayoutUpdated(f::EventHandler<f::IInspectable>{
                [state, a](auto const&, auto const&) noexcept { (void)a; state->Notify(); }});
            auto b = witness.New(1);
            tokens[1] = root.Loaded(x::RoutedEventHandler{
                [state, b](auto const&, auto const&) noexcept { (void)b; state->Notify(1); }});
            auto c = witness.New(2);
            tokens[2] = root.Unloaded(x::RoutedEventHandler{
                [state, c](auto const&, auto const&) noexcept { (void)c; state->Notify(-1); }});
            attached = true;
            return true;
        } catch (...) { return false; }
    }
    bool BindList(c::ListView const& list) noexcept {
        try {
            if (listEvents.Matches(list)) {
                signal->listActive = true;
                signal->materializeUntil = tv3eventpolicy::ContainerMaterializationUntil(GetTickCount64());
                return true;
            }
            signal->listActive = false;
            if (!listEvents.Detach()) return false;
            auto state = signal;
            if (!listEvents.Attach(list, [state](bool unloaded) noexcept { state->Notify(unloaded ? 3 : 2); })) return false;
            signal->listActive = true;
            signal->materializeUntil = tv3eventpolicy::ContainerMaterializationUntil(GetTickCount64());
            Wh_Log(L"ROOT_LIST container events registered owner=%lu", GetCurrentThreadId());
            return true;
        } catch (...) { signal->listActive = false; return false; }
    }
    bool Consume() noexcept { return std::exchange(signal->pending, false) || signal->urgent; }
    bool Detach() noexcept {
        if (!signal->owner.Current()) return false;
        signal->stopped = true;
        if (!listEvents.Detach()) return false;
        // Keep Loaded registered on hidden roots, without extending their
        // lifetime. Resolve the source only on its owner for revocation.
        try {
            auto root = source.get();
            if (!root) {
                if (witness.Live()) return false;
                for (auto& token : tokens) token.reset();
                attached = false;
                return true;
            }
            auto iface = root.as<x::IFrameworkElement>();
            auto abi = tv3events::native::Abi(iface);
            if (tokens[2] && SUCCEEDED(abi->remove_Unloaded(*tokens[2]))) tokens[2].reset();
            if (tokens[1] && SUCCEEDED(abi->remove_Loaded(*tokens[1]))) tokens[1].reset();
            if (tokens[0] && SUCCEEDED(abi->remove_LayoutUpdated(*tokens[0]))) tokens[0].reset();
            attached = false;
            return !tokens[0] && !tokens[1] && !tokens[2] && !witness.Live();
        } catch (...) { return false; }
    }
    ~RootWatch() { if (witness.Live() || listEvents.LiveDelegates()) Wh_Log(L"Unexpected root delegate lifetime"); }
};
// Text composition is observed on the editor itself. These additional events
// use lifetime witnesses; the four base events use the qualified ABI adapter.
struct EditorSignal {
    tv3events::native::OwnerThread owner;
    HWND window;
    bool composing = false, changed = false, stopped = false;
    const std::atomic<bool>& deliveryStopped;
    EditorSignal(HWND hwnd, const std::atomic<bool>& stopped) : window(hwnd), deliveryStopped(stopped) {}
    void Set(bool active) noexcept {
        if (deliveryStopped.load() || !owner.Owns(window) || stopped || stopping.load()) return;
        composing = active; changed = true;
        PostMessageW(window, kUpdate, 0, 0);
    }
};
struct EditorWatch {
    winrt::weak_ref<c::TextBox> source;
    std::shared_ptr<EditorSignal> signal;
    tv3events::CallbackWitness<3> witness;
    std::array<std::optional<winrt::event_token>, 3> tokens{};
    EditorWatch(c::TextBox const& box, HWND hwnd, const std::atomic<bool>& stopped)
        : source(winrt::make_weak(box)), signal(std::make_shared<EditorSignal>(hwnd, stopped)) {}
    bool Attach() noexcept {
        try {
            auto box = source.get();
            if (!box) return false;
            auto state = signal;
            auto a = witness.New(0);
            tokens[0] = box.TextCompositionStarted(f::TypedEventHandler<c::TextBox, c::TextCompositionStartedEventArgs>{
                [state, a](auto const&, auto const&) noexcept { (void)a; state->Set(true); }});
            auto b = witness.New(1);
            tokens[1] = box.TextCompositionEnded(f::TypedEventHandler<c::TextBox, c::TextCompositionEndedEventArgs>{
                [state, b](auto const&, auto const&) noexcept { (void)b; state->Set(false); }});
            auto c = witness.New(2);
            tokens[2] = box.LostFocus(x::RoutedEventHandler{
                [state, c](auto const&, auto const&) noexcept { (void)c; state->Set(false); }});
            return true;
        } catch (...) { return false; }
    }
    bool Detach() noexcept {
        if (!signal->owner.Current()) return false;
        signal->stopped = true;
        // Projection removals return void. Do not release until all witnesses
        // actually expire; repeated removals are harmless if already revoked.
        try {
            if (auto box = source.get()) {
                if (tokens[2]) box.LostFocus(*tokens[2]);
                if (tokens[1]) box.TextCompositionEnded(*tokens[1]);
                if (tokens[0]) box.TextCompositionStarted(*tokens[0]);
            }
        } catch (...) { return false; }
        if (witness.Live()) return false;
        for (auto& token : tokens) token.reset();
        return true;
    }
    ~EditorWatch() { if (witness.Live()) Wh_Log(L"Unexpected editor delegate lifetime"); }
};
struct Tracked {
    Entry entry;
    std::unique_ptr<NativeEvents> events;
    std::unique_ptr<EditorWatch> ime;
    bool attached = false;
    bool retire = false, suspend = false, imeUnavailable = false;
    explicit Tracked(x::FrameworkElement const& e, bool ed) : entry(e, ed) {}
    bool Detach() noexcept {
        bool ok = true;
        if (ime) { if (ime->Detach()) ime.reset(); else ok = false; }
        if (events) {
            if (events->Detach() == tv3events::Result::Complete && events->CanRelease()) events.reset();
            else ok = false;
        }
        if (ok) attached = false;
        return ok;
    }
};
struct ScrollWatch;
static void DeleteScrollWatch(ScrollWatch* p) noexcept;
static bool DetachScrollWatch(ScrollWatch& w) noexcept;
static unsigned LiveScrollWitnesses(ScrollWatch const& w) noexcept;
struct ScrollWatchDeleter {
    void operator()(ScrollWatch* p) const noexcept { DeleteScrollWatch(p); }
};
struct PendingRoot {
    WeakTarget root;
    std::optional<WeakTarget> anchor;
    std::unique_ptr<RootWatch> watch;
    std::unique_ptr<ScrollWatch, ScrollWatchDeleter> scrollWatch;
    unsigned epoch{};
    unsigned attempts{}, materializationAttempts{}, scrollAttempts{};
    ULONGLONG next{}, listProbeAt{};
    bool dirty = true, preseed = false, listProbePending = false;
    explicit PendingRoot(x::FrameworkElement const& element, unsigned current)
        : root(element), epoch(current) {}
    bool DetachScroll() noexcept {
        if (!scrollWatch) return true;
        if (!DetachScrollWatch(*scrollWatch)) return false;
        scrollWatch.reset();
        return true;
    }
    bool Detach() noexcept {
        bool ok = DetachScroll();
        if (watch) {
            if (watch->Detach()) watch.reset();
            else ok = false;
        }
        return ok;
    }
};
struct ThreadState {
    DWORD tid = GetCurrentThreadId();
    HANDLE thread = OpenThread(SYNCHRONIZE, FALSE, tid);
    std::atomic<HWND> endpoint{nullptr}, recovery{nullptr};
    std::atomic<bool> cleaned{false}, cleanupJoined{false};
    std::atomic<bool> deliveryStopped{false};
    std::atomic<tv3eventpolicy::EndpointEnd> endpointEnd{tv3eventpolicy::EndpointEnd::Active};
    bool abandoned = false; // engine thread only, never deleted off-apartment
    bool Dead() const noexcept { return thread && WaitForSingleObject(thread, 0) == WAIT_OBJECT_0; }
    bool Alive() const noexcept { return thread && WaitForSingleObject(thread, 0) == WAIT_TIMEOUT; }
    ~ThreadState() { if (thread) CloseHandle(thread); }
    unsigned generation{};
    Config cfg{};
    bool work = false, posted = false, timer = false, inEndpoint = false, rerun = false, cleaning = false, showPending = false;
    bool restored = true;
    unsigned restoreFailures{}, restoreGeneration{};
    void* cursor{};
    tv3refine::RootBudget rootBudget;
    FitCache cache;
    std::map<void*, std::unique_ptr<Tracked>> entries;
    std::map<void*, PendingRoot> pendingRoots;
};
struct Registry {
    std::mutex mutex;
    std::vector<ThreadState*> threads;
    Config config{};
};
static Registry* registry = nullptr;
static thread_local ThreadState* local = nullptr;
static UINT recoveryMessage = 0;
static std::atomic<ThreadState*> recoveryRequest{nullptr};
static std::atomic<HWND> recoveryTarget{nullptr};
static thread_local unsigned recoveryDepth = 0, endpointDepth = 0;
static LRESULT CALLBACK EndpointProc(HWND, UINT, WPARAM, LPARAM);
static void DisposeThread(ThreadState* state) noexcept { delete state; }
static bool IsTarget(PCWSTR n) {
    return n && (wcscmp(n, L"VirtualDesktopNameBlock") == 0 ||
                 wcscmp(n, L"VirtualDesktopCustomNameBlock") == 0);
}
static bool IsTarget(winrt::hstring const& n) { return IsTarget(n.c_str()); }
static void Arm() noexcept { sessionUntil.store(GetTickCount64() + 8000); }
static void BeginSession() noexcept {
    auto now = GetTickCount64();
    auto previous = lastBegin.load();
    if ((!previous || now - previous >= 300) && lastBegin.compare_exchange_strong(previous, now)) ++sessionEpoch;
    Arm();
}
static bool Session() noexcept { return GetTickCount64() < sessionUntil.load(); }
static bool EnsureThread() {
    if (stopping.load() || !nativeReady.load() || !registry) return false;
    if (local) return !local->cleaned.load() && !local->deliveryStopped.load() && local->endpoint.load();
    auto state = std::make_unique<ThreadState>();
    if (!state->thread) return false;
    {
        std::lock_guard lock(registry->mutex);
        if (stopping.load()) return false;
        // Dead speculative owners can exhaust the bounded registry across
        // a long session. Reap only signaled, empty, fully restored records;
        // no foreign XAML release, no loss of a prior restoration failure.
        for (auto it = registry->threads.begin(); it != registry->threads.end();) {
            if (tv3hardening::ReapableEmptyDeadOwner(**it)) {
                Wh_Log(L"OWNER_REAP_EMPTY_DEAD owner=%lu", (*it)->tid);
                DisposeThread(*it); it = registry->threads.erase(it);
            } else ++it;
        }
        if (registry->threads.size() >= 32) return false;
        state->cfg = registry->config;
        state->generation = generation.load();
        registry->threads.push_back(state.get());
        local = state.release();
    }
    // No foreign sends before endpoint publication. No lock across CreateWindow.
    HWND hwnd = CreateWindowExW(0, endpointClass, L"", 0, 0, 0, 0, 0,
                                HWND_MESSAGE, nullptr, endpointInstance, local);
    if (!hwnd) {
        local->cleaned.store(true);
        local->cleanupJoined.store(true);
        local = nullptr;
        Wh_Log(L"ENDPOINT creation failed");
        return false;
    }
    local->endpoint.store(hwnd);
    // Independent private transport for synchronous cleanup if the work
    // endpoint is destroyed by the apartment. No foreign-window hook.
    auto backup = CreateWindowExW(0, endpointClass, L"", 0, 0, 0, 0, 0,
                                  HWND_MESSAGE, nullptr, endpointInstance, local);
    if (!backup) Wh_Log(L"Recovery endpoint creation failed; repair available at unload");
    local->recovery.store(backup);
    Wh_Log(L"ENDPOINT owner=%lu", GetCurrentThreadId());
    return true;
}
static void RequestWork(ThreadState& s) noexcept {
    if (stopping.load() || s.cleaned.load() || s.deliveryStopped.load() || s.posted || !s.endpoint.load()) return;
    s.posted = PostMessageW(s.endpoint.load(), kUpdate, 0, 0) != FALSE;
    if (!s.posted) Wh_Log(L"ENDPOINT post failed");
}
static bool Retire(Tracked& t) noexcept {
    // Revoke first; no fitting writes can feed a stopped subscription.
    if (!t.Detach()) { t.retire = true; return false; }
    try { if (auto e = t.entry.weak.get()) return t.entry.Restore(e); }
    catch (...) { return false; }
    return true;
}
static void Invalidate(Tracked& t, unsigned reasons, ULONGLONG now);
static void EarlyTarget(HWND hwnd, Event event, void* id) noexcept;
static bool AttachTarget(Tracked& item, x::FrameworkElement const& e, ThreadState& s) {
    if (s.deliveryStopped.load()) return false;
    try {
        item.imeUnavailable = false;
        auto id = winrt::get_abi(e.as<f::IUnknown>());
        item.events = std::make_unique<NativeEvents>(e, s.endpoint.load(), kUpdate, EarlyTarget, id, &s.deliveryStopped);
        item.attached = item.events->Attach() == tv3events::Result::Complete;
        if (item.entry.editor && item.attached) {
            item.ime = std::make_unique<EditorWatch>(e.as<c::TextBox>(), s.endpoint.load(), s.deliveryStopped);
            if (!item.ime->Attach()) {
                if (!item.ime->Detach()) { item.attached = false; return false; }
                item.ime.reset(); item.imeUnavailable = true;
                Wh_Log(L"EVENTS IME unavailable; editor font shrink suppressed");
            }
        }
    } catch (...) { item.attached = false; }
    if (!item.attached) return false;
    item.suspend = false;
    if (item.entry.editor) item.entry.ApplyRenameLimit(e.as<c::TextBox>(), s.cfg);
    item.entry.request.Start(GetTickCount64()); s.work = true;
    if (discovered.fetch_add(1) < 64)
        Wh_Log(L"TARGET events attached kind=%ls thread=%lu", item.entry.editor ? L"editor" : L"label", s.tid);
    return true;
}
// Already on a guarded, bounded owner walk. Fit a freshly attached control
// on that turn rather than waiting for a second dispatch. No detachment here.
static void FitDiscovered(Tracked& t, x::FrameworkElement const& e, ThreadState& s) noexcept {
    auto& entry = t.entry;
    if (s.deliveryStopped.load() || s.generation != generation.load() || t.retire || t.suspend || !t.attached ||
        entry.failed || (t.ime && t.ime->signal->composing)) return;
    try {
        const auto now = GetTickCount64();
        if (!e.IsLoaded() || !entry.request.Active(now)) return;
        // Existing readback/verification belongs to the deferred endpoint.
        if (entry.verifyAt) return;
        auto cfg = s.cfg; if (t.imeUnavailable) cfg.editorShrink = false;
        const auto revision = entry.appliedRevision;
        entry.Update(e, cfg, s.cache, now);
        if (entry.appliedRevision != revision && entry.key && !entry.failed)
            Wh_Log(L"EARLY_FIT route=discovery kind=%ls elapsed_ms=%llu", entry.editor ? L"editor" : L"label", GetTickCount64() - now);
    } catch (...) {
        // Mark for transactional rollback on the endpoint; no revoke inside
        // a root event and no use of partially applied properties as geometry.
        t.retire = true;
        if (appliedErrors.fetch_add(1) < 12) Wh_Log(L"EARLY discovery update failed; rollback pending");
    }
}
static void Track(x::FrameworkElement const& e, bool earlyWalk) {
    if (!e || !IsTarget(e.Name()) || !FindGrid(e) || !EnsureThread()) return;
    bool ed = e.Name() == L"VirtualDesktopCustomNameBlock";
    if (ed ? !e.try_as<c::TextBox>() : !e.try_as<c::TextBlock>()) return;
    auto& s = *local;
    auto id = winrt::get_abi(e.as<f::IUnknown>());
    auto it = s.entries.find(id);
    if (it != s.entries.end()) {
        auto& t = *it->second;
        auto old = t.entry.weak.get();
        if (old && old == e && !t.retire && t.entry.editor == ed) {
            if (t.attached && !t.suspend) { Invalidate(t, 0, GetTickCount64()); FitDiscovered(t, e, s); return; }
            if (t.events || t.ime) {
                if (earlyWalk) { RequestWork(s); return; }
                if (!t.Detach()) return;
            }
            if (!e.IsLoaded() && !Session()) return; // only preattach in a bounded Show session
            if (AttachTarget(t, e, s)) { FitDiscovered(t, e, s); return; }
            t.retire = true;
        }
        if (earlyWalk) { t.retire = true; RequestWork(s); return; }
        if (!Retire(t)) { t.retire = true; return; }
        s.entries.erase(it);
    }
    if (s.entries.size() >= 256) return;
    // Registry owns the target before any delegate registration, including
    // failed or partial registration. Never destroy outstanding tokens.
    auto t = std::make_unique<Tracked>(e, ed);
    auto& item = *s.entries.emplace(id, std::move(t)).first->second;
    if (!AttachTarget(item, e, s)) {
        item.retire = true;
        Wh_Log(L"EVENTS attach failed; rollback pending");
        if (!earlyWalk && Retire(item)) s.entries.erase(id);
        else RequestWork(s);
    } else FitDiscovered(item, e, s);
}
static bool RestoreThread(ThreadState& s, bool settings = false, bool resetRename = true) noexcept {
    bool complete = true;
    for (auto& item : s.entries) {
        try {
            if (auto e = item.second->entry.weak.get())
                if (!(settings ? item.second->entry.RestoreForSettings(e, resetRename)
                               : item.second->entry.Restore(e))) complete = false;
        } catch (...) { complete = false; }
    }
    return complete;
}
static void Invalidate(Tracked& t, unsigned reasons, ULONGLONG now) {
    auto& entry = t.entry;
    auto e = entry.weak.get();
    if (!e) { t.retire = true; return; }
    if (!e.IsLoaded()) {
        // Drop strong event references on unload; retain only the weak fitting
        // record and applied values for a cached native card. Reattach on the
        // next proven root walk, without reverting it to Windows defaults.
        if (reasons & tv3events::native::Bit(Event::Unloaded)) t.suspend = true;
        return;
    }
    if (!FindGrid(e) || e.Name() != (entry.editor ? L"VirtualDesktopCustomNameBlock" : L"VirtualDesktopNameBlock")) {
        t.retire = true; return;
    }
    if (entry.failed) return;
    const bool needsLayout = !entry.have && (!entry.editor || local->cfg.editorExpand || local->cfg.editorShrink);
    bool dirty = needsLayout || (reasons & tv3events::native::Bit(Event::Loaded));
    if (entry.editor) {
        auto editor = e.as<c::TextBox>();
        dirty = dirty || (entry.pendingLimitRestore &&
            tv3refine::SafeRestoreLimit(entry.renameLimit.original, editor.Text().size(),
                                      editor.FocusState() != x::FocusState::Unfocused) && now - entry.lastLimitRetry >= 250) ||
            (local->cfg.extendRenameLimit && !entry.renameLimit.attempted && entry.renameLimit.attempts < 2);
        if (local->cfg.editorExpand || local->cfg.editorShrink)
            dirty = dirty || entry.NewTextMismatch(editor.Text());
    } else {
        auto label = e.as<c::TextBlock>();
        dirty = dirty || entry.NewTextMismatch(label.Text());
    }
    if (entry.environment) {
        auto root = e.XamlRoot(); auto grid = FindGrid(e);
        if (root && grid) {
            auto size = root.Size(); auto card = m::VisualTreeHelper::GetParent(grid);
            tv3refine::Environment observed{winrt::get_abi(root), winrt::get_abi(grid),
                winrt::get_abi(card), size.Width, size.Height, root.RasterizationScale()};
            if (observed.Valid() && !entry.environment->Same(observed)) {
                if (!entry.observedEnvironment || !entry.observedEnvironment->Same(observed)) {
                    entry.observedEnvironment = observed; ++entry.environmentRevision; dirty = true;
                }
            } else entry.observedEnvironment.reset();
        }
    }
    if (dirty && (!entry.request.Active(now) || (reasons & tv3events::native::Bit(Event::Text)))) {
        entry.request.Start(now); local->work = true;
    }
}
// Early route never drains the ledger, detaches a delegate, scans a root or
// fits unrelated controls from inside an event. All those operations remain
// on the private endpoint. A guard rejects recursive layout/text events.
static void EarlyTarget(HWND hwnd, Event event, void* id) noexcept {
    if (stopping.load() || !local || local->endpoint.load() != hwnd ||
        local->cleaned.load() || local->deliveryStopped.load() || local->inEndpoint || inside ||
        local->generation != generation.load()) return;
    Guard guard;
    if (!guard) return;
    auto& s = *local;
    auto it = s.entries.find(id);
    if (it == s.entries.end()) return;
    auto& t = *it->second;
    auto& entry = t.entry;
    if (!t.attached || t.suspend || t.retire || entry.failed ||
        !tv3eventpolicy::EarlyTargetAllowed(event == Event::Loaded, event == Event::SizeChanged,
            event == Event::Text, entry.editor, s.cfg.editorShrink, entry.have) ||
        (t.ime && t.ime->signal->composing)) return;
    try {
        auto e = entry.weak.get();
        if (!e || !e.IsLoaded() || !FindGrid(e)) return;
        auto now = GetTickCount64();
        if (entry.verifyAt) {
            if (event != Event::Text) return;
            auto current = entry.editor ? e.as<c::TextBox>().Text() : e.as<c::TextBlock>().Text();
            if (entry.MatchText(current)) return;
        }
        Invalidate(t, tv3events::native::Bit(event), now);
        if (t.retire || t.suspend || !entry.request.Active(now)) return;
        auto cfg = s.cfg; if (t.imeUnavailable) cfg.editorShrink = false;
        const auto revision = entry.appliedRevision;
        entry.Update(e, cfg, s.cache, now);
        if (entry.appliedRevision != revision && entry.key && !entry.failed)
            Wh_Log(L"EARLY_FIT route=event kind=%ls event=%u elapsed_ms=%llu", entry.editor ? L"editor" : L"label", static_cast<unsigned>(event), GetTickCount64() - now);
        // Never claim first-frame presentation; report actual route only.
        if (entry.request.Active(now)) RequestWork(s);
    } catch (...) {
        // Leave transactional recovery/restore to the deferred owner pass.
        // Do not fit again using partially applied layout as native geometry.
        t.retire = true;
        if (appliedErrors.fetch_add(1) < 12) Wh_Log(L"EARLY event update failed; deferred fallback");
    }
}
static void Tick() noexcept {
    if (inside || !local || stopping.load()) return;
    Guard guard;
    if (!guard || local->cleaned.load() || local->deliveryStopped.load()) return;
    auto& s = *local;
    auto now = GetTickCount64(); auto gen = generation.load();
    s.work = false;
    try {
        // Drain subscriptions before settings/fitting; an Unloaded or IME event
        // cannot be delayed behind an old pending request.
        for (auto it = s.entries.begin(); it != s.entries.end();) {
            auto& t = *it->second; auto& entry = t.entry;
            if (t.retire) {
                if (Retire(t)) { it = s.entries.erase(it); continue; }
                ++it; continue;
            }
            if (t.events && !t.suspend) {
                t.events->Drain([&](unsigned reasons) { Invalidate(t, reasons, now); });
                t.events->RetryPost();
            }
            if (t.ime && std::exchange(t.ime->signal->changed, false) && !t.ime->signal->composing)
                entry.request.Start(now);
            if (t.retire) {
                if (Retire(t)) { it = s.entries.erase(it); continue; }
            } else if (t.suspend) {
                if (t.Detach()) entry.request.Complete();
            } else if (!t.attached) {
                // An unloaded control is weakly retained only while it exists.
                try { if (!entry.weak.get()) { it = s.entries.erase(it); continue; } }
                catch (...) {}
            }
            ++it;
        }
        if (s.generation != gen) {
            if (s.restoreGeneration != gen) { s.restoreGeneration = gen; s.restoreFailures = 0; }
            bool composing = false;
            for (auto& item : s.entries) if (item.second->ime && item.second->ime->signal->composing) composing = true;
            if (composing || s.restoreFailures >= 3) return;
            Config nextConfig; unsigned nextGeneration;
            { std::lock_guard lock(registry->mutex);
              nextConfig = registry->config; nextGeneration = generation.load(); }
            const bool resetRename = s.cfg.extendRenameLimit != nextConfig.extendRenameLimit || s.cfg.renameLimit != nextConfig.renameLimit;
            if (!RestoreThread(s, true, resetRename)) {
                s.work = ++s.restoreFailures < 3; return;
            }
            s.restoreFailures = 0;
            s.cfg = nextConfig; s.generation = nextGeneration; s.cache.items.clear();
            for (auto& item : s.entries) { item.second->entry.failed = false; item.second->entry.request.Start(now); }
            for (auto& item : s.pendingRoots) { item.second.dirty = true; item.second.next = 0; item.second.scrollAttempts = 0; }
            RequestWork(s);
        }
        // Do not reset valid fits just because Win+Tab opens. All remaining
        // passes are driven by a real invalidation or a finite pending request.
        auto it = s.entries.upper_bound(s.cursor);
        const size_t count = s.entries.size(); unsigned updates = 0;
        const auto started = GetTickCount64();
        for (size_t i = 0; i < count; ++i) {
            if (it == s.entries.end()) it = s.entries.begin();
            auto current = it++; auto& t = *current->second; auto& entry = t.entry;
            if (t.retire || t.suspend || !t.attached || !entry.request.Active(now)) continue;
            if (t.ime && t.ime->signal->composing && s.cfg.editorShrink) continue;
            if (updates >= 16 || GetTickCount64() - started >= 12) { s.work = true; break; }
            s.cursor = current->first;
            try {
                auto e = entry.weak.get();
                if (!e) { t.retire = true; continue; }
                auto cfg = s.cfg; if (t.imeUnavailable) cfg.editorShrink = false;
                ++updates; entry.Update(e, cfg, s.cache, now);
            } catch (...) {
                try { if (auto e = entry.weak.get()) entry.Restore(e); } catch (...) {}
                entry.failed = true; entry.request.Complete();
                if (appliedErrors.fetch_add(1) < 12) Wh_Log(L"target update failed");
            }
            if (entry.request.Active(now)) s.work = true;
        }
        // Reclaim weak records for destroyed suspended controls without
        // touching any UI object from another thread.
        for (auto pos = s.entries.begin(); pos != s.entries.end();) {
            if (pos->second->suspend && !pos->second->events && !pos->second->ime) {
                try {
                    auto e = pos->second->entry.weak.get();
                    if (!e) { pos = s.entries.erase(pos); continue; }
                    if (!FindGrid(e) || !IsTarget(e.Name())) {
                        if (Retire(*pos->second)) { pos = s.entries.erase(pos); continue; }
                    }
                } catch (...) {}
            }
            ++pos;
        }
    } catch (...) { if (appliedErrors.fetch_add(1) < 12) Wh_Log(L"event update failed"); }
}
// Read only after the real thread handle is signaled, never on a live
// apartment. Witness expiry does not permit foreign-thread COM destruction.
static unsigned DeadOwnerWitnesses(ThreadState const& s) noexcept {
    unsigned live = 0;
    for (auto const& item : s.entries) {
        if (item.second->events) live += item.second->events->LiveDelegates();
        if (item.second->ime) live += item.second->ime->witness.Live();
    }
    for (auto const& item : s.pendingRoots) {
        if (item.second.watch) live += item.second.watch->witness.Live() + item.second.watch->listEvents.LiveDelegates();
        if (item.second.scrollWatch) live += LiveScrollWitnesses(*item.second.scrollWatch);
    }
    return live;
}
struct WalkBudget {
    unsigned count{}, targets{};
    bool earlyWalk = false;
    unsigned maxNodes = 2000;
    ULONGLONG maxMs = 12;
    ULONGLONG start = GetTickCount64();
    bool Available(unsigned depth) const noexcept {
        return depth <= 60 && count < maxNodes &&
               GetTickCount64() - start < maxMs && !stopping.load();
    }
};
static void Walk(x::DependencyObject const& node, unsigned depth, WalkBudget& b) {
    if (!node || !b.Available(depth)) return;
    ++b.count;
    if (auto fe = node.try_as<x::FrameworkElement>()) {
        if (IsTarget(fe.Name()) && FindGrid(fe)) {
            Track(fe, b.earlyWalk);
            ++b.targets;
        }
    }
    int n = m::VisualTreeHelper::GetChildrenCount(node);
    for (int i = 0; i < n && b.Available(depth + 1); ++i)
        Walk(m::VisualTreeHelper::GetChild(node, i), depth + 1, b);
}
