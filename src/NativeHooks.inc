// Native content hooks are discovery notifications only. They never apply
// XAML properties; the private owner endpoint handles bounded deferred work.
constexpr size_t slots = 5;
enum class Kind { RootGet, RootPut };
using RootGetFn = HRESULT(WINAPI*)(void*, void**);
using RootPutFn = HRESULT(WINAPI*)(void*, void*);
static std::array<RootGetFn, slots> rootGet{};
static std::array<RootPutFn, slots> rootPut{};
static HMODULE switcherCallerModule{};
static bool ExecutableInModule(HMODULE mod, void* addr);
static thread_local unsigned showThreadEpoch = 0;
static thread_local unsigned sourceTraceEpoch = 0, sourceTraceCount = 0;
static void TraceContent(PCWSTR route) noexcept {
    if (!nativeReady.load() || stopping.load() || inside || !Session()) return;
    const auto epoch = sessionEpoch.load();
    if (sourceTraceEpoch != epoch) { sourceTraceEpoch = epoch; sourceTraceCount = 0; }
    if (sourceTraceCount < 12) {
        ++sourceTraceCount;
        Wh_Log(L"CONTENT_SOURCE route=%ls owner=%lu epoch=%u", route, GetCurrentThreadId(), epoch);
    }
}
static std::atomic<unsigned> discoveryErrors{0};
static void DiscoveryError(PCWSTR source) noexcept {
    if (discoveryErrors.fetch_add(1) < 12) Wh_Log(L"DISCOVERY_ERROR %ls", source);
}
static void MarkShowThread() noexcept { showThreadEpoch = sessionEpoch.load(); }
static bool ShowThread() noexcept { return showThreadEpoch && showThreadEpoch == sessionEpoch.load(); }
// Exact desktop-list/card anchors, never an arbitrary XAML element.
static bool DesktopBar(x::FrameworkElement const& e) {
    return e.Name() == L"VirtualDesktopBar" || winrt::get_class_name(e) ==
        L"WindowsInternal.ComposableShell.Experiences.Switcher.VirtualDesktopBarElement";
}
static bool TimelineRoot(x::FrameworkElement const& e) {
    return winrt::get_class_name(e) ==
        L"WindowsInternal.ComposableShell.Experiences.Switcher.TaskViewTimeline";
}
// Full Task View's RootGridElement has VirtualDesktopBar as a direct child.
// Prefer that path to walking hundreds of window-preview descendants.
static x::FrameworkElement TimelineBar(x::FrameworkElement const& timeline) {
    int children = m::VisualTreeHelper::GetChildrenCount(timeline);
    for (int i = 0; i < children && i < 64; ++i) {
        auto grid = m::VisualTreeHelper::GetChild(timeline, i).try_as<c::Grid>();
        if (!grid || grid.Name() != L"RootGridElement") continue;
        for (int j = 0, n = m::VisualTreeHelper::GetChildrenCount(grid); j < n && j < 64; ++j) {
            auto child = m::VisualTreeHelper::GetChild(grid, j).try_as<x::FrameworkElement>();
            if (child && DesktopBar(child)) return child;
        }
    }
    return nullptr;
}
static c::ListView FindDesktopList(x::DependencyObject const& node, WalkBudget& budget, unsigned depth = 0) {
    if (!node || !budget.Available(depth)) return nullptr;
    ++budget.count;
    if (auto list = node.try_as<c::ListView>(); list && list.Name() == L"DesktopsList") return list;
    int n = m::VisualTreeHelper::GetChildrenCount(node);
    for (int i = 0; i < n && budget.Available(depth + 1); ++i)
        if (auto list = FindDesktopList(m::VisualTreeHelper::GetChild(node, i), budget, depth + 1)) return list;
    return nullptr;
}
static bool TaskViewAnchor(x::FrameworkElement const& e) {
    return TimelineRoot(e) || DesktopBar(e) ||
           winrt::get_class_name(e) ==
               L"WindowsInternal.ComposableShell.Experiences.Switcher."
               L"VirtualDesktopElementThemed";
}
static x::FrameworkElement FindAnchor(x::DependencyObject const& root,
                                      WalkBudget& budget) {
    if (!root) return nullptr;
    // Breadth-first: the desktop strip is often a sibling of the window
    // overview. Do not consume the cross-thread budget descending into one
    // large unrelated subtree before checking the shallower siblings.
    std::vector<std::pair<x::DependencyObject, unsigned>> queue;
    queue.emplace_back(root, 0);
    x::FrameworkElement card{nullptr};
    for (size_t i = 0; i < queue.size(); ++i) {
        auto [node, depth] = queue[i];
        if (!budget.Available(depth)) break;
        ++budget.count;
        if (!node) continue;
        if (auto e = node.try_as<x::FrameworkElement>()) {
            if (TimelineRoot(e)) { if (auto bar = TimelineBar(e)) return bar; return e; }
            if (DesktopBar(e)) return e;
            if (!card && TaskViewAnchor(e)) card = e;
        }
        int count = m::VisualTreeHelper::GetChildrenCount(node);
        for (int j = 0; j < count && queue.size() < budget.maxNodes &&
                            budget.Available(depth + 1); ++j)
            queue.emplace_back(m::VisualTreeHelper::GetChild(node, j), depth + 1);
    }
    return card; // evidence for the bounded, in-session root fallback
}
// Registration/assignment can be observed before Loaded is delivered. Subscribe only on an exact proved root; never walk or fit here.
// This breaks the dependency on the private HWND receiving its first wake.
static void PrimeProvedWatch(PendingRoot& candidate, x::FrameworkElement const& root, ThreadState& s) {
    if (candidate.watch || !TaskViewAnchor(root) || stopping.load() || s.deliveryStopped.load()) return;
    candidate.watch = std::make_unique<RootWatch>(root, s.endpoint.load(), s.deliveryStopped);
    const bool attached = candidate.watch->Attach();
    Wh_Log(L"ROOT_WATCH_PRIMED owner=%lu attached=%d loaded=%d class=%ls", s.tid,
           attached, root.IsLoaded(), winrt::get_class_name(root).c_str());
    // Partial registration stays in the ledger for owner-thread rollback.
    // Do not destroy it or change the visual tree from this hook.
}
static void QueueRoot(x::FrameworkElement const& root, bool force, bool nativeAssignment = false, PCWSTR route = L"content") {
    if (!root || !root.Dispatcher().HasThreadAccess()) return;
    auto id = winrt::get_abi(root.as<f::IUnknown>());
    auto epoch = sessionEpoch.load();
    // Known roots can be invalidated even when the Show session is over.
    if (local && local->deliveryStopped.load()) return;
    if (local) {
        auto it = local->pendingRoots.find(id);
        if (it != local->pendingRoots.end()) {
            auto previous = it->second.root.get();
            if (previous && previous == root) {
                auto& candidate = it->second;
                const bool neededWatch = !candidate.watch && TaskViewAnchor(root);
                PrimeProvedWatch(candidate, root, *local);
                if (neededWatch || candidate.epoch != epoch || force) {
                    if (candidate.epoch != epoch || (force && !candidate.watch)) candidate.attempts = 0;
                    candidate.epoch = epoch; candidate.dirty = true; candidate.next = 0;
                    candidate.preseed = candidate.preseed || nativeAssignment;
                    candidate.materializationAttempts = 0;
                    RequestWork(*local);
                }
                return;
            }
            if (!it->second.Detach()) return;
            local->pendingRoots.erase(it);
        }
    }
    // A content assignment can precede Show. Admit outside the session
    // only exact native roots or assignments directly from the switcher.
    const bool proved = TaskViewAnchor(root);
    if ((!Session() && !proved && !nativeAssignment) || !EnsureThread()) return;
    auto& candidates = local->pendingRoots;
    for (auto it = candidates.begin(); it != candidates.end();) {
        try {
            if ((!it->second.root.get() || (!it->second.anchor && !it->second.preseed && it->second.epoch != epoch)) &&
                it->second.Detach()) { it = candidates.erase(it); continue; }
        } catch (...) { /* unavailable is not expired */ }
        ++it;
    }
    const size_t limit = ShowThread() ? 8 : 4;
    if (proved && candidates.size() >= limit) {
        // A proved root must not be starved by speculative candidates.
        auto unused = std::find_if(candidates.begin(), candidates.end(), [](auto const& item) {
            return !item.second.anchor && !item.second.watch && !item.second.scrollWatch;
        });
        if (unused != candidates.end() && unused->second.Detach()) candidates.erase(unused);
    }
    // Reserve two bounded slots for full roots/bars if earlier per-card
    // registrations filled the normal allowance. Never evict live delegates.
    const bool canonical = proved && (TimelineRoot(root) || DesktopBar(root));
    if (candidates.size() >= limit + (canonical ? 2u : 0u) ||
        (!proved && !local->rootBudget.Admit(epoch, ShowThread()))) return;
    auto& candidate = candidates.try_emplace(id, root, epoch).first->second;
    if (proved) candidate.anchor.emplace(root);
    candidate.preseed = nativeAssignment && !proved;
    PrimeProvedWatch(candidate, root, *local);
    if (rootTraces.fetch_add(1) < 96)
        Wh_Log(L"ROOT_CAPTURE route=%ls owner=%lu epoch=%u force=%d proved=%d class=%ls", route, local->tid, epoch, force, proved, winrt::get_class_name(root).c_str());
    RequestWork(*local);
}
static void InspectRoot(void* abi, bool force, bool nativeAssignment = false) noexcept {
    if (!abi || inside || stopping.load() || !nativeReady.load() || (!Session() && !local && !force && !nativeAssignment)) return;
    Guard guard;
    if (!guard) return;
    try {
        x::UIElement root{nullptr};
        winrt::copy_from_abi(root, abi);
        QueueRoot(root.try_as<x::FrameworkElement>(), force, nativeAssignment, force ? L"put" : L"get");
    } catch (...) { DiscoveryError(L"queue root"); }
}
static void TryCurrentWindow() noexcept {
    if (inside || stopping.load() || !nativeReady.load() || !ShowThread()) return;
    Guard guard;
    if (!guard) return;
    try {
        // Window::Current is not a reliable XAML Island root provider.
        // Keep it only as a supplementary route, never as proof of discovery.
        if (auto w = x::Window::Current()) QueueRoot(w.Content().try_as<x::FrameworkElement>(), true, false, L"window");
        else if (rootTraces.fetch_add(1) < 96) Wh_Log(L"WINDOW_CURRENT unavailable owner=%lu", GetCurrentThreadId());
    } catch (...) { DiscoveryError(L"window"); }
}
// Walk only on the private endpoint or after the native Show has returned.
// No 100/500 ms initial gate. Retries are scheduled only for pending work.
static bool ScanRoots(bool knownOnly = false, void* onlyRoot = nullptr) noexcept {
    if (!local || inside || stopping.load() || !nativeReady.load()) return false;
    Guard guard;
    if (!guard || local->cleaned.load() || local->deliveryStopped.load()) return false;
    auto& s = *local;
    auto now = GetTickCount64(); auto epoch = sessionEpoch.load();
    bool more = false, walked = false;
    for (auto it = s.pendingRoots.begin(); it != s.pendingRoots.end();) {
        auto& candidate = it->second;
        if ((onlyRoot && it->first != onlyRoot) ||
            (knownOnly && !candidate.anchor && !candidate.watch)) {
            more = more || candidate.dirty; ++it; continue;
        }
        try {
            auto root = candidate.root.get();
            if (!root || (!candidate.anchor && !candidate.watch && ((!Session() && !candidate.preseed) || (candidate.epoch != epoch && !candidate.preseed)))) {
                if (!onlyRoot && candidate.Detach()) { it = s.pendingRoots.erase(it); continue; }
                ++it; continue;
            }
            if (candidate.watch && candidate.watch->Consume()) {
                candidate.dirty = true;
                if (std::exchange(candidate.watch->signal->urgent, false)) candidate.next = 0;
                // New layout is a real notification, not a fixed polling loop.
                // Keep the minimum spacing between repeated layout walks.
                // Initial Show/Content work still bypasses that spacing.
            }
            if (Session() && candidate.epoch != epoch) {
                candidate.epoch = epoch; candidate.attempts = 0; candidate.materializationAttempts = 0;
                candidate.dirty = true; candidate.next = 0;
            }
            // An inline Loaded/layout pass may consume the only notification.
            // Retain an independent, deferred list-binding request so early
            // fitting cannot permanently starve the narrower event route.
            if (candidate.listProbePending) {
                if (!onlyRoot && now >= candidate.listProbeAt) {
                    candidate.dirty = true; candidate.next = 0;
                } else {
                    // The request may be the only remaining work. Keep the
                    // owner timer alive until the deferred pass is due.
                    more = true;
                }
            }
            if (!candidate.dirty) { ++it; continue; }
            if (walked || now < candidate.next) { more = true; ++it; continue; }
            auto anchor = candidate.anchor ? candidate.anchor->get() : x::FrameworkElement{nullptr};
            if (candidate.watch && candidate.watch->signal->unloaded && !root.IsLoaded()) {
                // Do not revoke the only notification that can tell us when
                // the same native root reloads. RootWatch holds no strong UI ref.
                candidate.dirty = false;
                candidate.listProbePending = false;
                ++it; continue;
            }
            if (anchor && (!TaskViewAnchor(anchor) ||
                (anchor.XamlRoot() && root.XamlRoot() && anchor.XamlRoot() != root.XamlRoot()))) {
                anchor = nullptr; candidate.anchor.reset();
            }
            if (!anchor) {
                // For already proven roots, a layout event permits rediscovery
                // even after the Show session ended. Unrelated roots get a
                // small finite search budget and never receive subscriptions.
                if (!candidate.watch && ((!Session() && !candidate.preseed) || candidate.attempts >= tv3eventpolicy::maxRootAttempts ||
                    !s.rootBudget.Search(epoch, ShowThread()))) {
                    candidate.dirty = false;
                    candidate.listProbePending = false;
                    if (!candidate.watch && !candidate.anchor && candidate.Detach()) { it = s.pendingRoots.erase(it); continue; }
                    ++it; continue;
                }
                ++candidate.attempts;
                WalkBudget budget;
                if (!ShowThread() && !candidate.watch) {
                    budget.maxNodes = tv3eventpolicy::CrossThreadNodes(candidate.attempts);
                    budget.maxMs = 4;
                }
                anchor = FindAnchor(root, budget);
                walked = true;
                if (!anchor) {
                    if (rootTraces.fetch_add(1) < 96)
                        Wh_Log(L"ROOT_MISS owner=%lu attempt=%u nodes=%u epoch=%u", s.tid, candidate.attempts, budget.count, epoch);
                    candidate.listProbePending = false;
                    candidate.dirty = !candidate.watch && candidate.attempts < tv3eventpolicy::maxRootAttempts && (Session() || candidate.preseed);
                    // First attempt is immediate. Later bounded attempts retain
                    // coverage for templates materialized after the animation.
                    candidate.next = now + tv3eventpolicy::RootRetry(candidate.attempts);
                    more = more || candidate.dirty;
                    if (!candidate.dirty && !candidate.watch && candidate.Detach()) { it = s.pendingRoots.erase(it); continue; }
                    ++it; continue;
                }
                candidate.anchor.emplace(anchor);
                candidate.preseed = false;
            }
            // Subscribe only after proof of the native desktop subtree, also
            // when a known weak anchor is rediscovered before its next Loaded.
            if (candidate.watch && !candidate.watch->attached) {
                if (onlyRoot || !candidate.Detach()) { ++it; continue; }
            }
            if (!candidate.watch) {
                candidate.watch = std::make_unique<RootWatch>(root, s.endpoint.load(), s.deliveryStopped);
                if (!candidate.watch->Attach()) {
                    Wh_Log(L"ROOT layout event registration failed");
                    if (candidate.Detach()) candidate.watch.reset();
                }
            }
            candidate.dirty = false;
            candidate.next = now + 16;
            // A realized template can be watched before Loaded; no geometry is
            // fabricated. Hidden roots outside a Show session are not reattached.
            if (!anchor.IsLoaded() && !Session()) { candidate.listProbePending = false; ++it; continue; }
            WalkBudget budget;
            budget.earlyWalk = onlyRoot != nullptr;
            if (TimelineRoot(anchor)) {
                // Root may be alive before the native template is applied.
                // Loaded/layout plus bounded retry will locate the bar.
                if (auto bar = TimelineBar(anchor)) Walk(bar, 0, budget);
                else Walk(anchor, 0, budget); // bounded fallback for other templates
            } else if (DesktopBar(anchor)) Walk(anchor, 0, budget);
            else if (onlyRoot) {
                // A card proves the subtree, not its siblings. Keep this
                // callback local; the endpoint scans the proved full root.
                Walk(anchor, 0, budget);
                candidate.dirty = true;
                candidate.next = now;
                more = true;
            } else Walk(root, 0, budget); // root already proved by exact card class
            using ListAction = tv3eventpolicy::ListProbeAction;
            const auto listAction = tv3eventpolicy::PlanListProbe(
                budget.targets && candidate.watch && candidate.watch->attached &&
                    !candidate.watch->signal->listActive,
                onlyRoot != nullptr, now, candidate.listProbeAt);
            if (listAction == ListAction::Wait) {
                candidate.listProbePending = true;
                more = true;
            } else {
                candidate.listProbePending = false;
                if (listAction == ListAction::Bind) {
                    candidate.listProbeAt = now + 250;
                    auto bar = TimelineRoot(anchor) ? TimelineBar(anchor) : (DesktopBar(anchor) ? anchor : x::FrameworkElement{nullptr});
                    if (bar) {
                        WalkBudget listBudget;
                        listBudget.maxNodes = 512; listBudget.maxMs = 4;
                        if (auto list = FindDesktopList(bar, listBudget)) candidate.watch->BindList(list);
                    }
                }
            }
            walked = true;
            if (budget.targets && rootHits.fetch_add(1) < 24)
                Wh_Log(L"ROOT targets=%u nodes=%u thread=%lu", budget.targets, budget.count, s.tid);
            // A recognized bar may precede its generated cards. A finite
            // materialization retry is independent of pointer/layout input.
            if (tv3eventpolicy::RetryMaterialization(budget.targets, Session(), candidate.materializationAttempts)) {
                ++candidate.materializationAttempts;
                candidate.dirty = true;
                candidate.next = now + tv3eventpolicy::RootRetry(candidate.materializationAttempts);
                more = true;
            }
            if (rootTraces.fetch_add(1) < 96)
                Wh_Log(L"ROOT_SCAN owner=%lu targets=%u nodes=%u retry=%d epoch=%u", s.tid, budget.targets, budget.count, candidate.dirty, epoch);
            ++it;
        } catch (...) { candidate.dirty = false; candidate.listProbePending = false; DiscoveryError(L"scan root"); ++it; }
    }
    return more;
}
template <size_t I>
HRESULT WINAPI RootGetHook(void* self, void** out) {
    auto hr = rootGet[I](self, out);
    if (SUCCEEDED(hr) && out && *out) { TraceContent(L"get"); InspectRoot(*out, false); }
    return hr;
}
template <size_t I>
HRESULT WINAPI RootPutHook(void* self, void* value) {
    auto hr = rootPut[I](self, value);
    if (SUCCEEDED(hr) && value && nativeReady.load()) {
        TraceContent(L"put");
        InspectRoot(value, true, ExecutableInModule(switcherCallerModule, __builtin_return_address(0)));
    }
    return hr;
}
#define TVHOOKS(F) {F<0>, F<1>, F<2>, F<3>, F<4>}
constexpr std::array<RootGetFn, slots> rootGetHooks = TVHOOKS(RootGetHook);
constexpr std::array<RootPutFn, slots> rootPutHooks = TVHOOKS(RootPutHook);
#undef TVHOOKS
static bool ExecutableInModule(HMODULE mod, void* addr) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!mod || !addr || !VirtualQuery(addr, &mbi, sizeof(mbi)) ||
        mbi.AllocationBase != mod || mbi.State != MEM_COMMIT ||
        (mbi.Protect & PAGE_GUARD))
        return false;
    auto p = mbi.Protect & 0xff;
    return p == PAGE_EXECUTE || p == PAGE_EXECUTE_READ ||
           p == PAGE_EXECUTE_READWRITE || p == PAGE_EXECUTE_WRITECOPY;
}
struct XamlCandidate {
    void* address{};
    Kind kind;
    PCWSTR label;
    bool conflict = false;
};
static unsigned InstallXaml(HMODULE mod) {
    switcherCallerModule = GetModuleHandleW(L"twinui.pcshell.dll");
    XamlCandidate candidates[] = {
        {nullptr, Kind::RootGet, L"Source.get_Content"},
        {nullptr, Kind::RootGet, L"Source.forward.get_Content"},
        {nullptr, Kind::RootPut, L"Source.forward.put_Content"},
        {nullptr, Kind::RootGet, L"Root.get_Content"},
        {nullptr, Kind::RootGet, L"Root.forward.get_Content"},
    };
    // Windows.UI.Xaml.dll
    WindhawkUtils::SYMBOL_HOOK hooks[] = {
        {{L"public: long __cdecl "
          L"DirectUI::DesktopWindowXamlSourceGenerated::get_Content(struct "
          L"Windows::UI::Xaml::IUIElement * *)"},
         &candidates[0].address,
         nullptr,
         true},
        {{L"private: virtual long __cdecl ctl::interface_forwarder<struct "
          L"Windows::UI::Xaml::Hosting::IDesktopWindowXamlSource,class "
          L"DirectUI::DesktopWindowXamlSourceGenerated>::get_Content(struct "
          L"Windows::UI::Xaml::IUIElement * *)"},
         &candidates[1].address,
         nullptr,
         true},
        {{L"private: virtual long __cdecl ctl::interface_forwarder<struct "
          L"Windows::UI::Xaml::Hosting::IDesktopWindowXamlSource,class "
          L"DirectUI::DesktopWindowXamlSourceGenerated>::put_Content(struct "
          L"Windows::UI::Xaml::IUIElement *)"},
         &candidates[2].address,
         nullptr,
         true},
        {{L"public: long __cdecl "
          L"DirectUI::XamlRootGenerated::get_Content(struct "
          L"Windows::UI::Xaml::IUIElement * *)"},
         &candidates[3].address,
         nullptr,
         true},
        {{L"private: virtual long __cdecl ctl::interface_forwarder<struct "
          L"Windows::UI::Xaml::IXamlRoot,class "
          L"DirectUI::XamlRootGenerated>::get_Content(struct "
          L"Windows::UI::Xaml::IUIElement * *)"},
         &candidates[4].address,
         nullptr,
         true},
    };
    if (!WindhawkUtils::HookSymbols(mod, hooks, ARRAYSIZE(hooks)))
        return 0;
    if (stopping.load())
        return 0;
    // The official resolver selects one match per literal. Reject aliases across
    // incompatible ABI categories and never hook the same address twice.
    std::vector<XamlCandidate> found;
    for (auto a : candidates) {
        if (!ExecutableInModule(mod, a.address)) {
            Wh_Log(L"SYMBOL %ls unavailable", a.label);
            continue;
        }
        auto it = std::find_if(found.begin(), found.end(), [&](auto const& q) {
            return q.address == a.address;
        });
        if (it != found.end()) {
            if (it->kind != a.kind)
                it->conflict = true;
            continue;
        }
        found.push_back(a);
    }
    size_t g = 0, p = 0;
    unsigned installed = 0;
    for (auto const& a : found) {
        if (a.conflict)
            continue;
        BOOL ok = FALSE;
        if (a.kind == Kind::RootGet && g < slots) {
            ok = WindhawkUtils::SetFunctionHook(reinterpret_cast<RootGetFn>(a.address), rootGetHooks[g], &rootGet[g]);
            ++g;
        } else if (a.kind == Kind::RootPut && p < slots) {
            ok = WindhawkUtils::SetFunctionHook(reinterpret_cast<RootPutFn>(a.address), rootPutHooks[p], &rootPut[p]);
            ++p;
        }
        if (ok) ++installed;
        Wh_Log(L"HOOK %ls %ls", a.label, ok ? L"registered" : L"skipped");
    }
    Wh_Log(L"CAPABILITY root=%u", installed);
    return installed;
}
