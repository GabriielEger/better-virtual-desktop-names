// Last-resort transport repair, only during stopped runtime cleanup. Inspired
// by the thread-scoped RunFromWindowThread pattern in Taskbar Labels (GPLv3).
// Never dispatch XAML work from the hook; create a private endpoint and join
// its synchronous cleanup after the temporary hook has been removed.
struct RecoverySearch { DWORD tid; HWND found{}; };
static BOOL CALLBACK FindRecoveryWindow(HWND hwnd, LPARAM param) {
    auto& search = *reinterpret_cast<RecoverySearch*>(param);
    DWORD pid = 0;
    if (GetWindowThreadProcessId(hwnd, &pid) == search.tid && pid == GetCurrentProcessId()) {
        search.found = hwnd; return FALSE;
    }
    return TRUE;
}
static LRESULT CALLBACK RecoveryHook(int code, WPARAM wp, LPARAM lp) {
    ++recoveryDepth;
    auto result = CallNextHookEx(nullptr, code, wp, lp);
    if (code == HC_ACTION && lp && recoveryDepth == 1 && stopping.load()) {
        const auto& msg = *reinterpret_cast<CWPSTRUCT const*>(lp);
        auto* state = recoveryRequest.load();
        if (state && msg.message == recoveryMessage && msg.hwnd == recoveryTarget.load() &&
            state->tid == GetCurrentThreadId() && state->Alive() && !OwnsEndpoint(*state, state->recovery.load()) &&
            !state->inEndpoint && !inside && !endpointDepth && state->endpointEnd.load() != tv3eventpolicy::EndpointEnd::Closing &&
            (!local || local == state)) {
            local = state;
            auto hwnd = CreateWindowExW(0, endpointClass, L"", 0, 0, 0, 0, 0,
                                       HWND_MESSAGE, nullptr, endpointInstance, state);
            if (hwnd) state->recovery.store(hwnd);
        }
    }
    --recoveryDepth;
    return result;
}
static bool RecoverEndpoint(ThreadState& s) noexcept {
    if (!stopping.load() || !s.Alive() || !recoveryMessage) return false;
    RecoverySearch search{s.tid};
    EnumThreadWindows(s.tid, FindRecoveryWindow, reinterpret_cast<LPARAM>(&search));
    if (!search.found) {
        // Message-only native windows are not returned by EnumThreadWindows.
        for (HWND hwnd = nullptr; (hwnd = FindWindowExW(HWND_MESSAGE, hwnd, nullptr, nullptr)); )
            if (!FindRecoveryWindow(hwnd, reinterpret_cast<LPARAM>(&search))) break;
    }
    if (!search.found || !s.Alive()) return false;
    DWORD pid = 0;
    if (GetWindowThreadProcessId(search.found, &pid) != s.tid || pid != GetCurrentProcessId()) return false;
    recoveryTarget.store(search.found); recoveryRequest.store(&s);
    auto hook = SetWindowsHookExW(WH_CALLWNDPROC, RecoveryHook, nullptr, s.tid);
    if (!hook) { recoveryRequest.store(nullptr); recoveryTarget.store(nullptr); return false; }
    SendMessageW(search.found, recoveryMessage, 0, 0);
    // No timeout-as-success. If the target dies, its hook cannot execute again.
    while (!UnhookWindowsHookEx(hook) && !s.Dead()) {
        if (GetLastError() == ERROR_INVALID_HOOK_HANDLE) break;
        Wh_Log(L"CLEANUP temporary recovery hook removal blocked"); Sleep(50);
    }
    recoveryRequest.store(nullptr); recoveryTarget.store(nullptr);
    // The next private synchronous call also rejects a nested hook frame.
    // If creation failed, the caller retries; never report success prematurely.
    return OwnsEndpoint(s, s.recovery.load());
}
