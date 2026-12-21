// A message-only window is a private owner-thread transport, not a subclass
// or hook on Explorer's dispatch functions. All timers are callback-less and
// only exist while a finite fit/discovery request is pending.
static void PrepareKnownRoots(ThreadState& s) noexcept {
    for (auto& item : s.pendingRoots) {
        auto& candidate = item.second;
        if (!candidate.anchor && !candidate.watch) continue;
        candidate.dirty = true; candidate.next = 0;
        candidate.materializationAttempts = 0;
        candidate.scrollAttempts = 0;
        candidate.listProbeAt = 0;
        if (candidate.watch) candidate.watch->signal->listActive = false;
    }
    for (auto& item : s.entries) {
        auto& target = *item.second;
        if (target.attached && !target.suspend && !target.retire && !target.entry.failed)
            target.entry.request.Start(GetTickCount64());
    }
}
static void RunOwnerWork(ThreadState& s, bool knownOnly = false) noexcept {
    if (stopping.load() || !nativeReady.load() || s.cleaned.load() || s.deliveryStopped.load() || !s.endpoint.load() || s.inEndpoint) return;
    s.inEndpoint = true;
    if (std::exchange(s.showPending, false)) PrepareKnownRoots(s);
    s.posted = false;
    if (s.timer) { KillTimer(s.endpoint.load(), kRetry); s.timer = false; }
    const bool rootsPending = ScanRoots(knownOnly);
    if (!s.deliveryStopped.load()) {
        Tick();
        ReconcileScroll(s);
    }
    s.inEndpoint = false;
    if (!stopping.load() && !s.deliveryStopped.load() && s.endpoint.load() && (rootsPending || s.work)) {
        s.timer = SetTimer(s.endpoint.load(), kRetry, 16, nullptr) != 0;
        if (!s.timer) Wh_Log(L"ENDPOINT retry timer unavailable");
    }
    if (std::exchange(s.rerun, false)) RequestWork(s);
}
static void TryEarlyOwnerPass(HWND hwnd, void* rootId) noexcept {
    if (local && local->endpoint.load() == hwnd && !inside && !local->inEndpoint &&
        local->generation == generation.load()) {
        // Only the notifying proven root; no Tick, teardown or unrelated tree.
        ScanRoots(true, rootId);
        RequestWork(*local);
    }
}
static bool DetachOwner(ThreadState& s) noexcept {
    if (GetCurrentThreadId() != s.tid || s.inEndpoint) return false;
    bool detached = true;
    for (auto& root : s.pendingRoots) if (!root.second.Detach()) detached = false;
    for (auto& target : s.entries) if (!target.second->Detach()) detached = false;
    if (!detached) return false;
    // Property restoration is separate from executable callback lifetime.
    // Do not block safe unload on an active long rename's deferred cap.
    s.restored = RestoreThread(s) && s.restored;
    s.entries.clear(); s.pendingRoots.clear(); s.cache.items.clear();
    s.deliveryStopped.store(true);
    return true;
}
static void RetryBlockedWake(ThreadState& state) noexcept {
    // A nested pump can consume the only posted update outside RunOwnerWork.
    // Keep a callback-less owner timer armed until the guard has exited.
    if (!stopping.load() && !state.deliveryStopped.load() && state.endpoint.load() && !state.timer) {
        state.timer = SetTimer(state.endpoint.load(), kRetry, 32, nullptr) != 0;
        if (!state.timer) Wh_Log(L"WAKE retry timer unavailable owner=%lu", state.tid);
        else if (wakeTraces.fetch_add(1) < 32) Wh_Log(L"WAKE blocked; retry armed owner=%lu", state.tid);
    }
}
static bool OwnsEndpoint(ThreadState const& s, HWND hwnd) noexcept;
struct EndpointFrame {
    EndpointFrame() noexcept { ++endpointDepth; }
    ~EndpointFrame() { --endpointDepth; }
};
static LRESULT CALLBACK EndpointProc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
    EndpointFrame frame;
    if (message == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return TRUE;
    }
    auto* state = reinterpret_cast<ThreadState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!state || state != local) return DefWindowProcW(hwnd, message, wp, lp);
    if (message == kShow && hwnd == state->endpoint.load() && !stopping.load()) {
        // Unlike an ordinary wake, this invalidates known roots even when
        // rapid/nested Show calls share the same session epoch.
        state->showPending = true;
        if (!tv3eventpolicy::ConsumeWake(false, state->inEndpoint || inside, state->posted, state->rerun)) {
            RetryBlockedWake(*state); return 0;
        }
        RunOwnerWork(*state); return 0;
    }
    if (hwnd == state->endpoint.load() && (message == kUpdate || (message == WM_TIMER && wp == kRetry))) {
        const bool blocked = state->inEndpoint || inside;
        if (!tv3eventpolicy::ConsumeWake(message == kUpdate, blocked, state->posted, state->rerun)) {
            RetryBlockedWake(*state); return 0;
        }
        RunOwnerWork(*state); return 0;
    }
    if (message == kCleanup) {
        if (!stopping.load() || state->inEndpoint || inside || state->cleaning || recoveryDepth || endpointDepth != 1) return 0;
        state->cleaning = true;
        if (!DetachOwner(*state)) { state->cleaning = false; return 0; }
        if (state->timer) { if (auto primary = state->endpoint.load()) KillTimer(primary, kRetry); state->timer = false; }
        // Destroy both private transports on their owner. Destroy the window
        // receiving this synchronous message last, so the sender joins return.
        auto destroy = [state](HWND window) noexcept {
            if (!window) return true;
            if (!OwnsEndpoint(*state, window)) {
                // Never destroy a recycled handle; discard only the stale slot.
                if (state->endpoint.load() == window) state->endpoint.store(nullptr);
                if (state->recovery.load() == window) state->recovery.store(nullptr);
                return true;
            }
            MSG msg{};
            // Never consume WM_QUIT or any other window's queued work.
            while (PeekMessageW(&msg, window, 0, 0, PM_NOREMOVE) && msg.hwnd == window && msg.message != WM_QUIT) {
                if (!PeekMessageW(&msg, window, msg.message, msg.message, PM_REMOVE)) break;
                if (msg.message == WM_QUIT) { PostQuitMessage(static_cast<int>(msg.wParam)); break; }
            }
            return DestroyWindow(window) != FALSE;
        };
        auto other = hwnd == state->endpoint.load() ? state->recovery.load() : state->endpoint.load();
        if (!destroy(other) || !destroy(hwnd)) { state->cleaning = false; return 0; }
        state->cleaning = false;
        state->endpointEnd.store(tv3eventpolicy::EndpointEnd::Active);
        state->cleaned.store(true);
        local = nullptr;
        Wh_Log(L"CLEANUP owner=%lu callbacks=revoked restored=%d", state->tid, state->restored);
        return 1;
    }
    if (message == WM_NCDESTROY) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        // A failed CreateWindow or independently destroyed backup has no work
        // transport to invalidate. The main window remains usable.
        if (hwnd == state->recovery.load()) {
            state->recovery.store(nullptr);
            return DefWindowProcW(hwnd, message, wp, lp);
        }
        if (hwnd != state->endpoint.load()) return DefWindowProcW(hwnd, message, wp, lp);
        state->deliveryStopped.store(true);
        if (state->timer) { KillTimer(hwnd, kRetry); state->timer = false; }
        if (state->cleaning) {
            state->endpoint.store(nullptr);
            return DefWindowProcW(hwnd, message, wp, lp);
        }
        using End = tv3eventpolicy::EndpointEnd;
        state->endpointEnd.store(End::Closing);
        const bool detached = !state->inEndpoint && !inside && DetachOwner(*state);
        const auto result = DefWindowProcW(hwnd, message, wp, lp);
        state->endpoint.store(nullptr);
        // No cleaned acknowledgement until a separate synchronous private
        // window call joins this WndProc return (or the thread exits).
        state->endpointEnd.store(detached ? End::Detached : End::Lost);
        return result;
    }
    return DefWindowProcW(hwnd, message, wp, lp);
}
static bool RegisterEndpoint() noexcept {
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<PCWSTR>(&EndpointProc), &module)) return false;
    endpointInstance = module;
    recoveryMessage = RegisterWindowMessageW(L"Windhawk_BetterVirtualDesktopNames_Recovery_3011");
    if (!recoveryMessage) return false;
    WNDCLASSW cls{}; cls.lpfnWndProc = EndpointProc;
    cls.hInstance = endpointInstance; cls.lpszClassName = endpointClass;
    endpointAtom = RegisterClassW(&cls);
    return endpointAtom != 0;
}
static void UnregisterEndpoint() noexcept {
    if (!endpointAtom) return;
    // No callback-bearing class may survive mod unload. Only our private
    // class is registered, with no windows remaining on the normal path.
    while (!UnregisterClassW(endpointClass, endpointInstance)) {
        if (GetLastError() == ERROR_CLASS_DOES_NOT_EXIST) break;
        Wh_Log(L"ENDPOINT class unregister blocked; retrying");
        Sleep(50);
    }
    endpointAtom = 0;
}
static void WakeOwners(bool show = false) noexcept;
static void BeforeShow() noexcept {
    // Existing roots can be fitted before native Show presents them. Never
    // inspect unrelated roots from this path; first creation uses Loaded.
    if (stopping.load()) return;
    // Show may be on a different thread than XAML. Wake known owner
    // endpoints before the native call without a cross-thread blocking send.
    Wh_Log(L"SHOW_REQUEST owner=%lu epoch=%u", GetCurrentThreadId(), sessionEpoch.load());
    WakeOwners(true);
    TryCurrentWindow();
    if (!local || inside || local->inEndpoint) return;
    local->showPending = true;
    RunOwnerWork(*local, true);
}
static void AfterShow() noexcept {
    TryCurrentWindow();
    // Earliest explicit safe owner-thread opportunity after native Show.
    // A newly allocated control may still require its first actual layout.
    if (local && !inside && !local->inEndpoint) RunOwnerWork(*local);
    WakeOwners();
}
static bool OwnsEndpoint(ThreadState const& s, HWND hwnd) noexcept {
    DWORD pid = 0;
    return hwnd && GetWindowThreadProcessId(hwnd, &pid) == s.tid &&
           pid == GetCurrentProcessId() &&
           GetWindowLongPtrW(hwnd, GWLP_USERDATA) == reinterpret_cast<LONG_PTR>(&s);
}
static void WakeOwners(bool show) noexcept {
    if (!registry) return;
    std::lock_guard lock(registry->mutex);
    for (auto* s : registry->threads)
        if (!s->cleaned.load() && !s->deliveryStopped.load())
            if (auto hwnd = s->endpoint.load(); OwnsEndpoint(*s, hwnd))
                PostMessageW(hwnd, show ? kShow : kUpdate, 0, 0);
}

