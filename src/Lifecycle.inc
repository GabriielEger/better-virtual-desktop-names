// Native Show calls are only session triggers; their opaque this/parameters
// are never interpreted as objects. The resolved signatures are exact.
using ShowTaskFn = HRESULT(WINAPI*)(void*, void*, void*, int);
using ShowSwitcherFn = HRESULT(WINAPI*)(void*, void*, int);
static ShowTaskFn showTask{}, showGaming{};
static ShowSwitcherFn showSwitcher{};
static HRESULT WINAPI ShowTaskHook(void* self,
                                   void* manager,
                                   void* monitor,
                                   int flags) {
    if (!stopping.load() && nativeReady.load()) {
        BeginSession();
        MarkShowThread();
        BeforeShow();
    }
    auto hr = showTask(self, manager, monitor, flags);
    if (!stopping.load() && nativeReady.load()) {
        Arm();
        AfterShow();
        Wh_Log(L"SESSION TaskViewHost::Show hr=0x%08X",
               static_cast<unsigned>(hr));
    }
    return hr;
}
static HRESULT WINAPI ShowGamingHook(void* self,
                                     void* manager,
                                     void* monitor,
                                     int flags) {
    if (!stopping.load() && nativeReady.load()) {
        BeginSession();
        MarkShowThread();
        BeforeShow();
    }
    auto hr = showGaming(self, manager, monitor, flags);
    if (!stopping.load() && nativeReady.load()) {
        Arm();
        AfterShow();
    }
    return hr;
}
static HRESULT WINAPI ShowSwitcherHook(void* self, void* monitor, int flags) {
    if (!stopping.load() && nativeReady.load()) {
        BeginSession();
        MarkShowThread();
        BeforeShow();
    }
    auto hr = showSwitcher(self, monitor, flags);
    if (!stopping.load() && nativeReady.load()) {
        Arm();
        AfterShow();
    }
    return hr;
}
static unsigned InstallHost(HMODULE mod) {
    if (!mod)
        return 0;
    struct H { void* address{}; };
    H h[3]{};
    // twinui.pcshell.dll
    WindhawkUtils::SYMBOL_HOOK hooks[] = {
        {{L"public: virtual long __cdecl TaskViewHost::Show(struct "
          L"IImmersiveMonitorManager *,struct IImmersiveMonitor *,enum "
          L"ALL_UP_VIEW_FLAGS)"},
         &h[0].address,
         nullptr,
         true},
        {{L"public: virtual long __cdecl XamlGamingTaskViewHost::Show(struct "
          L"IImmersiveMonitorManager *,struct IImmersiveMonitor *,enum "
          L"ALL_UP_VIEW_FLAGS)"},
         &h[1].address,
         nullptr,
         true},
        {{L"public: virtual long __cdecl "
          L"VirtualDesktopSwitcherHost::Show(struct IImmersiveMonitor *,enum "
          L"VIRTUAL_DESKTOP_SWITCHER_INVOKE_DETAILS)"},
         &h[2].address,
         nullptr,
         true}};
    if (!WindhawkUtils::HookSymbols(mod, hooks, ARRAYSIZE(hooks)) ||
        stopping.load())
        return 0;
    unsigned count = 0;
    static constexpr PCWSTR labels[] = {L"TaskViewHost::Show", L"XamlGamingTaskViewHost::Show", L"VirtualDesktopSwitcherHost::Show"};
    for (size_t i = 0; i < ARRAYSIZE(h); ++i) {
        if (!ExecutableInModule(mod, h[i].address)) {
            Wh_Log(L"HOST_SYMBOL %ls unavailable", labels[i]);
            continue;
        }
        bool duplicate = false;
        for (size_t j = 0; j < ARRAYSIZE(h); ++j)
            if (i != j && h[i].address == h[j].address)
                duplicate = true;
        bool ok = false;
        if (!duplicate) {
            if (i == 0) ok = WindhawkUtils::SetFunctionHook(reinterpret_cast<ShowTaskFn>(h[i].address), ShowTaskHook, &showTask);
            if (i == 1) ok = WindhawkUtils::SetFunctionHook(reinterpret_cast<ShowTaskFn>(h[i].address), ShowGamingHook, &showGaming);
            if (i == 2) ok = WindhawkUtils::SetFunctionHook(reinterpret_cast<ShowSwitcherFn>(h[i].address), ShowSwitcherHook, &showSwitcher);
        }
        if (ok) ++count;
        Wh_Log(L"HOST_SYMBOL %ls %ls", labels[i], ok ? L"registered" : L"skipped");
    }
    return count;
}
static HANDLE bootstrapStop = nullptr, bootstrapThread = nullptr;
static HMODULE xamlReference = nullptr, hostReference = nullptr;
static std::atomic<bool> bootstrapDone{false};
static DWORD ShellPid() noexcept {
    DWORD pid = 0;
    if (auto hwnd = GetShellWindow()) GetWindowThreadProcessId(hwnd, &pid);
    return pid;
}
// Only the bootstrap worker calls these helpers. On a transient module
// disappearance, release the partial acquisition before waiting again.
static bool AcquireBootstrapModules() noexcept {
    HMODULE xaml = nullptr, host = nullptr;
    if (!GetModuleHandleExW(0, L"Windows.UI.Xaml.dll", &xaml))
        return false;
    if (!GetModuleHandleExW(0, L"twinui.pcshell.dll", &host)) {
        FreeLibrary(xaml);
        return false;
    }
    xamlReference = xaml;
    hostReference = host;
    return true;
}
static bool WaitBootstrapRetry(unsigned& delay) noexcept {
    const auto wait = WaitForSingleObject(bootstrapStop, delay);
    if (wait != WAIT_TIMEOUT) {
        if (wait != WAIT_OBJECT_0)
            Wh_Log(L"INACTIVE bootstrap wait failed");
        return false;
    }
    delay = tv3hardening::NextBootstrapDelay(delay);
    return !stopping.load();
}
// Bootstrap is independent of Explorer message and loader traffic. It checks
// only module presence and shell identity on its own worker. The stop event
// interrupts the bounded backoff; no UI object or loader hook is involved.
// Module references remain held until Windhawk removes the native hooks.
static DWORD WINAPI Bootstrap(void*) noexcept {
    try {
        unsigned delay = 125;
        while (!stopping.load()) {
            auto pid = ShellPid();
            auto decision = tv3hardening::DecideBootstrap(
                stopping.load(), pid, GetCurrentProcessId(),
                GetModuleHandleW(L"Windows.UI.Xaml.dll") != nullptr,
                GetModuleHandleW(L"twinui.pcshell.dll") != nullptr);
            if (decision == tv3hardening::BootstrapAction::RejectProcess) {
                Wh_Log(L"inactive: non-shell Explorer");
                break;
            }
            if (decision == tv3hardening::BootstrapAction::Stop)
                break;
            if (decision == tv3hardening::BootstrapAction::Wait ||
                !AcquireBootstrapModules()) {
                if (!WaitBootstrapRetry(delay))
                    break;
                continue;
            }
            if (stopping.load())
                break;
            auto start = GetTickCount64();
            auto xamlCount = InstallXaml(xamlReference);
            auto hostCount = stopping.load() ? 0 : InstallHost(hostReference);
            if (!stopping.load() &&
                tv3hardening::CanActivate(xamlCount, hostCount)) {
                BeginSession();
                if (!Wh_ApplyHookOperations()) {
                    Wh_Log(L"INACTIVE apply hooks failed");
                } else if (!stopping.load()) {
                    nativeReady.store(true);
                    Wh_Log(L"READY 3.0.11 xaml=%u host=%u resolve_ms=%llu",
                           xamlCount, hostCount, GetTickCount64() - start);
                    Wh_Log(L"SCROLL config enabled=%u",
                           scrollEnabled.load() ? 1u : 0u);
                }
            } else
                Wh_Log(
                    L"INACTIVE unsupported symbols xaml=%u "
                    L"host=%u",
                    xamlCount, hostCount);
            break;
        }
    } catch (...) {
        Wh_Log(L"INACTIVE bootstrap exception");
    }
    bootstrapDone.store(true);
    return 0;
}
static void ReleaseBootstrap() noexcept {
    if (bootstrapThread) {
        CloseHandle(bootstrapThread);
        bootstrapThread = nullptr;
    }
    if (bootstrapStop) {
        CloseHandle(bootstrapStop);
        bootstrapStop = nullptr;
    }
    if (hostReference) {
        FreeLibrary(hostReference);
        hostReference = nullptr;
    }
    if (xamlReference) {
        FreeLibrary(xamlReference);
        xamlReference = nullptr;
    }
}
}  // namespace tv3
BOOL Wh_ModInit() {
    using namespace tv3;
    auto pid = ShellPid();
    if (pid && pid != GetCurrentProcessId())
        return FALSE;
    try {
        registry = new Registry;
        registry->config = ReadConfig();
        scrollEnabled.store(registry->config.scrollAnywhere);
        stopping.store(false);
        bootstrapStop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!bootstrapStop || !RegisterEndpoint()) {
            stopping.store(true);
            UnregisterEndpoint();
            ReleaseBootstrap();
            delete registry;
            registry = nullptr;
            return FALSE;
        }
        return TRUE;
    } catch (...) {
        stopping.store(true);
        UnregisterEndpoint();
        ReleaseBootstrap();
        delete registry;
        registry = nullptr;
        return FALSE;
    }
}
void Wh_ModAfterInit() {
    using namespace tv3;
    bootstrapThread = CreateThread(nullptr, 0, Bootstrap, nullptr, 0, nullptr);
    if (!bootstrapThread) {
        bootstrapDone.store(true);
        Wh_Log(L"INACTIVE worker creation failed");
        return;
    }
    Wh_Log(L"WAITING for shell/native modules");
}
void Wh_ModSettingsChanged() {
    using namespace tv3;
    Guard guard;
    if (!guard || stopping.load() || !registry)
        return;
    try {
        auto config = ReadConfig();
        {
            std::lock_guard lock(registry->mutex);
            registry->config = config;
            ++generation;
            scrollEnabled.store(config.scrollAnywhere);
        }
        Wh_Log(L"SCROLL config enabled=%u", config.scrollAnywhere ? 1u : 0u);
        WakeOwners();
    } catch (...) {
        Wh_Log(L"SETTINGS update rejected");
    }
}
void Wh_ModBeforeUninit() {
    using namespace tv3;
    stopping.store(true);
    nativeReady.store(false);
    scrollEnabled.store(false);
    if (bootstrapStop)
        SetEvent(bootstrapStop);
    // HookSymbols is synchronous and not cancellable. Never unload executable
    // code while the worker still runs, even if symbol downloading is slow.
    if (bootstrapThread) {
        if (WaitForSingleObject(bootstrapThread, 2000) != WAIT_OBJECT_0) {
            Wh_Log(L"CLEANUP waiting for in-flight symbol resolution");
            WaitForSingleObject(bootstrapThread, INFINITE);
        }
    }
    // A concurrent hook apply may have published READY before the worker
    // observed stopping. Reassert inactivity after the worker is joined.
    nativeReady.store(false);
    workGate.Close();
    while (!workGate.Idle()) Sleep(10);
    CleanupOwners();
    UnregisterEndpoint();
}
void Wh_ModUninit() {
    using namespace tv3;
    // New visual work is closed before hook removal. Do not destroy state
    // while a previously entered UI operation is still using it.
    while (!workGate.Idle())
        Sleep(10);
    unsigned uncleaned = 0;
    unsigned disposed = 0, abandoned = 0;
    // The engine has removed hooks. Do not release apartment-bound XAML state
    // from a foreign thread. A live unresponsive apartment remains a release gate.
    // Dead-owner witness timeouts are explicitly abandoned and reported, not clean.
    if (registry) {
        for (auto* state : registry->threads) {
            if (!state->cleaned.load() || !state->restored)
                ++uncleaned;
            if (state->abandoned) { ++abandoned; continue; }
            DisposeThread(state);
            ++disposed;
        }
        delete registry;
        registry = nullptr;
    }
    ReleaseBootstrap();
    Wh_Log(
        L"END discovered=%u updateErrors=%u uncleanedThreadStates=%u "
        L"disposedThreadStates=%u abandonedThreadStates=%u",
        discovered.load(), appliedErrors.load(), uncleaned, disposed, abandoned);
}
