// Isolated native test of the exact production recovery transport. No Explorer.
namespace recoveryprobe {
using tv3eventpolicy::EndpointEnd;
struct ThreadState {
    DWORD tid{};
    HANDLE thread{}, ready{};
    HWND native{};
    std::atomic<HWND> recovery{nullptr};
    std::atomic<EndpointEnd> endpointEnd{EndpointEnd::Lost};
    bool inEndpoint = false;
    bool Dead() const noexcept { return WaitForSingleObject(thread, 0) == WAIT_OBJECT_0; }
    bool Alive() const noexcept { return WaitForSingleObject(thread, 0) == WAIT_TIMEOUT; }
};
static std::atomic<bool> stopping{true};
static UINT recoveryMessage{};
static HINSTANCE endpointInstance{};
static constexpr wchar_t endpointClass[] = L"BetterVirtualDesktopNames.RecoveryProbe";
static thread_local ThreadState* local = nullptr;
static thread_local bool inside = false;
static thread_local unsigned recoveryDepth = 0, endpointDepth = 0;
static std::atomic<ThreadState*> recoveryRequest{nullptr};
static std::atomic<HWND> recoveryTarget{nullptr};
static void Wh_Log(PCWSTR, ...) noexcept {}
static bool OwnsEndpoint(ThreadState const& state, HWND hwnd) noexcept {
    DWORD pid = 0;
    return hwnd && GetWindowThreadProcessId(hwnd, &pid) == state.tid &&
        pid == GetCurrentProcessId() && GetWindowLongPtrW(hwnd, GWLP_USERDATA) == reinterpret_cast<LONG_PTR>(&state);
}
#include "../src/RecoveryTransport.inc"
constexpr UINT probeCleanup = WM_APP + 0x423;
static LRESULT CALLBACK Proc(HWND hwnd, UINT message, WPARAM wp, LPARAM lp) {
    if (message == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return TRUE;
    }
    auto* state = reinterpret_cast<ThreadState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == probeCleanup && state && state == local && !recoveryDepth && GetCurrentThreadId() == state->tid) {
        Check(DestroyWindow(hwnd) != FALSE, "recovery private window destruction");
        return 1;
    }
    if (message == WM_NCDESTROY && state) {
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        state->recovery.store(nullptr);
    }
    return DefWindowProcW(hwnd, message, wp, lp);
}
static DWORD WINAPI Worker(void* param) {
    auto& state = *static_cast<ThreadState*>(param);
    state.tid = GetCurrentThreadId();
    // Only a message-only window is available to recover this owner.
    state.native = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0,
        HWND_MESSAGE, nullptr, endpointInstance, nullptr);
    Check(state.native != nullptr, "recovery test native window");
    SetEvent(state.ready);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    DestroyWindow(state.native);
    return 0;
}
static void Run() {
    endpointInstance = GetModuleHandleW(nullptr);
    recoveryMessage = RegisterWindowMessageW(L"BetterVirtualDesktopNames.RecoveryProbe.Msg");
    Check(recoveryMessage != 0, "recovery message registration");
    WNDCLASSW cls{}; cls.hInstance = endpointInstance; cls.lpfnWndProc = Proc; cls.lpszClassName = endpointClass;
    Check(RegisterClassW(&cls) != 0, "recovery class registration");
    ThreadState state;
    state.ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    Check(state.ready != nullptr, "recovery ready event");
    state.thread = CreateThread(nullptr, 0, Worker, &state, 0, nullptr);
    Check(state.thread != nullptr, "recovery worker creation");
    Check(WaitForSingleObject(state.ready, 5000) == WAIT_OBJECT_0, "recovery worker ready");
    Check(RecoverEndpoint(state), "repair missing private window on live owner");
    auto window = state.recovery.load();
    Check(window && OwnsEndpoint(state, window), "recovered private window owner");
    Check(SendMessageW(window, probeCleanup, 0, 0) == 1 && !state.recovery.load(), "synchronous recovery barrier");
    Check(!recoveryRequest.load() && !recoveryTarget.load(), "recovery request cleared");
    // Repeat on the same live owner, proving the transient hook was removed.
    Check(RecoverEndpoint(state), "repeat private recovery");
    Check(SendMessageW(state.recovery.load(), probeCleanup, 0, 0) == 1 && !state.recovery.load(), "repeat recovery cleanup");
    Check(PostThreadMessageW(state.tid, WM_QUIT, 0, 0) != FALSE, "recovery worker quit");
    Check(WaitForSingleObject(state.thread, 5000) == WAIT_OBJECT_0, "recovery worker joined");
    Check(!RecoverEndpoint(state), "dead owner recovery rejected");
    CloseHandle(state.thread); CloseHandle(state.ready);
    Check(UnregisterClassW(endpointClass, endpointInstance) != FALSE, "recovery class unregistered");
    std::puts("PASS N10 live-owner recovery bridge and synchronous private barrier");
}
} // namespace recoveryprobe
