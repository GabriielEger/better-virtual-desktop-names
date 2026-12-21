#define TVPRO_PROBE_DIAGNOSTICS 1
// SPDX-License-Identifier: GPL-3.0-only
// Standalone Windows SDK qualification host. Never loads/injects into Explorer.
#include "NativeElementEvents.hpp"
#include "NativeListEvents.hpp"
#include "../src/EventRuntimePolicy.hpp"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <windows.ui.xaml.hosting.desktopwindowxamlsource.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <thread>
#include <system_error>
#include <memory>

namespace n = tv3events::native;
namespace x = n::x;
namespace c = n::c;
namespace h = x::Hosting;
using tv3events::Event;
using tv3events::Result;
constexpr UINT kWork = WM_APP + 17, kDetach = WM_APP + 18;
constexpr LRESULT kDetached = 0x7650;

[[noreturn]] static void Fail(char const* message) noexcept {
    std::fprintf(stderr, "FAIL native probe: %s\n", message);
    std::fflush(nullptr);
    // Deliberately exit ONLY this disposable test process. Avoid unwinding
    // an adapter with unrevoked handlers. Not an unload policy for Explorer.
    ExitProcess(1);
}
static void Check(bool value, char const* message) { if (!value) Fail(message); }

static auto Snapshot(n::NativeElementEvents const& a) {
    std::array<unsigned, n::count> counts{};
    for (unsigned i = 0; i < n::count; ++i) counts[i] = a.Calls(static_cast<Event>(i));
    return counts;
}

struct Host {
    HWND window{}, child{};
    std::atomic<bool> deliveryStopped{false};
    std::unique_ptr<n::NativeElementEvents> labelEvents, editorEvents;
    c::TextBlock labelControl{nullptr};
    c::TextBox editorControl{nullptr};
    unsigned workPasses = 0;
    struct EarlyCounts { HWND owner{}; unsigned calls{}, text{}, wrong{}, writeErrors{}; c::TextBlock* label{}; };
    EarlyCounts labelEarly, editorEarly;
    unsigned labelEarlyAtDetach{}, editorEarlyAtDetach{};
    static void Early(HWND hwnd, Event event, void* cookie) noexcept {
        auto& e = *static_cast<EarlyCounts*>(cookie);
        if (hwnd != e.owner || GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) ++e.wrong;
        ++e.calls;
        if (event == Event::Text) {
            ++e.text;
            // Exercise a real local style write in the isolated XAML callback.
            // Never modify Text itself or touch a different control.
            if (e.label) try {
                (*e.label).FontSize(13.0);
                (*e.label).TextWrapping(x::TextWrapping::Wrap);
            } catch (...) { ++e.writeErrors; }
        }
    }
    std::array<unsigned, 2> textPasses{};
    std::array<unsigned, n::count> labelAtDetach{}, editorAtDetach{};
    unsigned workAtDetach = 0;
    bool pendingAtDetach = false;
    unsigned dispatchErrors = 0;
    bool detached = false;
    static LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) noexcept {
        auto self = reinterpret_cast<Host*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            auto cs = reinterpret_cast<CREATESTRUCTW*>(l);
            self = static_cast<Host*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (!self) return DefWindowProcW(hwnd, msg, w, l);
        try {
            switch (msg) {
            case WM_SIZE:
                if (self->child) {
                    RECT rc{}; GetClientRect(hwnd, &rc);
                    SetWindowPos(self->child, nullptr, 0, 0, rc.right, rc.bottom,
                                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                }
                return 0;
            case kWork: {
                auto update = [&](unsigned source, unsigned reasons) {
                    ++self->workPasses;
                    if (reasons & n::Bit(Event::Text)) ++self->textPasses[source];
                };
                if (self->labelEvents) self->labelEvents->Drain(
                    [&](unsigned reasons) { update(0, reasons); });
                if (self->editorEvents) self->editorEvents->Drain(
                    [&](unsigned reasons) { update(1, reasons); });
                return 0;
            }
            case kDetach:
                if (self->labelEvents && self->editorEvents) {
                    // Stage invalidation on the owner immediately before detach,
                    // without pumping messages between staging and revocation.
                    // A preexisting post might have been consumed while waiting
                    // for the foreign sender; it is not sufficient evidence.
                    try { self->labelControl.Text(L"label queued immediately before detach"); }
                    catch (...) { ++self->dispatchErrors; }
                    try { self->editorControl.Text(L"editor queued immediately before detach"); }
                    catch (...) { ++self->dispatchErrors; }
                    self->pendingAtDetach = self->labelEvents->HasPostedWork() ||
                                            self->editorEvents->HasPostedWork();
                    // Always attempt both revocations. A failure on one source
                    // must not prevent stopping the other source.
                    const auto label = self->labelEvents->Detach();
                    const auto editor = self->editorEvents->Detach();
                    if (label != Result::Complete || editor != Result::Complete)
                        return 0;
                    self->detached = self->labelEvents->CanRelease() &&
                                     self->editorEvents->CanRelease();
                    if (self->detached) {
                        // Snapshot at successful revocation, not after the caller's
                        // message pump (which may dispatch additional messages).
                        self->labelAtDetach = Snapshot(*self->labelEvents);
                        self->editorAtDetach = Snapshot(*self->editorEvents);
                        self->workAtDetach = self->workPasses;
                        self->labelEarlyAtDetach = self->labelEarly.calls;
                        self->editorEarlyAtDetach = self->editorEarly.calls;
                    }
                    return self->detached ? kDetached : 0;
                }
                return 0;
            case WM_CLOSE: return 0; // bounded autonomous test; no mid-test destruction
            case WM_NCDESTROY:
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                break;
            }
        } catch (...) { ++self->dispatchErrors; }
        return DefWindowProcW(hwnd, msg, w, l);
    }
};

// Bounded message pump for this standalone UI host, not a global hook.
// Sleep/PeekMessage are test-only, no mutation of the user's Task View.
template<class Predicate>
static bool PumpUntil(Predicate predicate, unsigned milliseconds) {
    auto end = GetTickCount64() + milliseconds;
    do {
        MSG msg{};
        // Bound each batch so a message storm cannot starve the deadline.
        for (unsigned n = 0; n < 128 && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE); ++n) {
            if (msg.message == WM_QUIT) Fail("unexpected WM_QUIT during qualification");
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (predicate()) return true;
        MsgWaitForMultipleObjectsEx(0, nullptr, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    } while (GetTickCount64() < end);
    return predicate();
}
static void PumpFor(unsigned ms) { (void)PumpUntil([] { return false; }, ms); }
static bool Seen(n::NativeElementEvents const& a, n::NativeElementEvents const& b, Event event) {
    return a.Calls(event) && b.Calls(event);
}

#include "recovery_probe.inc"

static void Run() {
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    // Keep all XAML references scoped on this STA; close the island and manager
    // before COM uninitialization. Use an explicit shutdown on every test failure.
    auto manager = h::WindowsXamlManager::InitializeForCurrentThread();
    auto host = std::make_unique<Host>();
    const auto instance = GetModuleHandleW(nullptr);
    constexpr wchar_t klass[] = L"TVPRO.NativeEventProbe.PrivateWindow";
    WNDCLASSW wc{};
    wc.lpfnWndProc = Host::Proc; wc.hInstance = instance; wc.lpszClassName = klass;
    Check(RegisterClassW(&wc) != 0, "RegisterClassW");
    host->window = CreateWindowExW(0, klass, L"TVPRO native event qualification (isolated)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 520, 300,
        nullptr, nullptr, instance, host.get());
    Check(host->window != nullptr, "CreateWindowExW");
    {
        h::DesktopWindowXamlSource island;
        auto interop = island.as<IDesktopWindowXamlSourceNative>();
        winrt::check_hresult(interop->AttachToWindow(host->window));
        winrt::check_hresult(interop->get_WindowHandle(&host->child));
        Check(host->child != nullptr, "XAML island HWND");
        c::StackPanel panel;
        c::TextBlock label;
        c::TextBox editor;
        host->labelControl = label;
        host->editorControl = editor;
        label.Text(L"Initial desktop name"); label.Width(260); label.Height(40);
        editor.Text(L"Initial editable name"); editor.Width(260); editor.Height(45);
        host->labelEarly.owner = host->editorEarly.owner = host->window;
        host->labelEarly.label = &host->labelControl;
        host->labelEvents = std::make_unique<n::NativeElementEvents>(label, host->window, kWork, Host::Early, &host->labelEarly, &host->deliveryStopped);
        host->editorEvents = std::make_unique<n::NativeElementEvents>(editor, host->window, kWork, Host::Early, &host->editorEarly, &host->deliveryStopped);
        Check(host->labelEvents->Attach() == Result::Complete, "label attach");
        Check(host->editorEvents->Attach() == Result::Complete, "editor attach");
        auto& le = *host->labelEvents;
        auto& ee = *host->editorEvents;
        Check(le.LiveDelegates() == 4 && ee.LiveDelegates() == 4, "delegate registration witness");
        std::puts("PASS N01 native subscriptions: 8 delegates");
        panel.Children().Append(label); panel.Children().Append(editor);
        island.Content(panel);
        RECT rc{}; GetClientRect(host->window, &rc);
        Check(SetWindowPos(host->child, nullptr, 0, 0, rc.right, rc.bottom,
            SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW) != FALSE, "size island");
        ShowWindow(host->window, SW_SHOW); UpdateWindow(host->window);
        Check(PumpUntil([&] { return Seen(le, ee, Event::Loaded) &&
            Seen(le, ee, Event::SizeChanged); }, 5000), "Loaded/SizeChanged not observed");
        std::puts("PASS N02 Loaded and SizeChanged for both controls");
        PumpFor(150); // drain initial layout notifications
        auto lText = le.Calls(Event::Text), eText = ee.Calls(Event::Text);
        auto beforeWork = host->workPasses;
        const auto labelEarlyText = host->labelEarly.text, editorEarlyText = host->editorEarly.text;
        const auto beforeTextPasses = host->textPasses;
        // Multiple writes before explicitly pumping messages. Verify deferred
        // text work for each source separately; do not assume XAML raises
        // every native text notification synchronously.
        for (int i = 0; i < 10; ++i) {
            label.Text(winrt::to_hstring(i));
            editor.Text(winrt::to_hstring(i));
        }
        Check(host->workPasses == beforeWork, "work executed inline in callback");
        Check(PumpUntil([&] { return le.Calls(Event::Text) > lText &&
            ee.Calls(Event::Text) > eText &&
            host->textPasses[0] > beforeTextPasses[0] &&
            host->textPasses[1] > beforeTextPasses[1]; }, 3000),
            "text invalidation or deferred pass missing for one or both controls");
        Check(host->labelEarly.text > labelEarlyText && host->editorEarly.text > editorEarlyText &&
            !host->labelEarly.wrong && !host->editorEarly.wrong, "early notification missing or wrong owner");
        Check(!host->labelEarly.writeErrors && label.FontSize() == 13.0 &&
            label.TextWrapping() == x::TextWrapping::Wrap, "early local style write failed");
        std::printf("N03 early_label_text=%u early_editor_text=%u\n", host->labelEarly.text-labelEarlyText, host->editorEarly.text-editorEarlyText);
        std::printf("N03 label_text_passes=%u editor_text_passes=%u\n",
            host->textPasses[0] - beforeTextPasses[0],
            host->textPasses[1] - beforeTextPasses[1]);
        std::puts("PASS N03 text callbacks and deferred text work for both controls");
        panel.Children().Clear();
        Check(PumpUntil([&] { return Seen(le, ee, Event::Unloaded); }, 5000),
            "Unloaded not observed");
        auto oldL = le.Calls(Event::Loaded), oldE = ee.Calls(Event::Loaded);
        panel.Children().Append(label); panel.Children().Append(editor);
        Check(PumpUntil([&] { return le.Calls(Event::Loaded) > oldL &&
            ee.Calls(Event::Loaded) > oldE; }, 5000), "reload not observed");
        Check(le.LiveDelegates() == 4 && ee.LiveDelegates() == 4,
            "delegate registration changed during reload");
        std::puts("PASS N04 unload/reload without duplicate subscriptions");
        // A lost endpoint fences callbacks without claiming token revocation.
        PumpFor(100);
        auto fenceLabel = Snapshot(le), fenceEditor = Snapshot(ee);
        auto fenceWork = host->workPasses;
        host->deliveryStopped.store(true);
        label.Text(L"fenced label"); editor.Text(L"fenced editor");
        PumpFor(100);
        Check(Snapshot(le) == fenceLabel && Snapshot(ee) == fenceEditor &&
              host->workPasses == fenceWork, "delivery fence leaked callback/work");
        Check(le.LiveDelegates() == 4 && ee.LiveDelegates() == 4, "fence is not revocation");
        std::puts("PASS delivery fence while delegates retained");
        host->deliveryStopped.store(false); // test only: exercise real owner detach next

        // Attempt detach from another thread: adapter must reject it before
        // accessing XAML. Then a synchronous SendMessage to the private owner
        // HWND runs both revocations on that STA. The endpoint lives until join.
        // A timeout is NOT accepted as success; runner bounds this isolated EXE.
        std::atomic<bool> complete{false};
        std::atomic<bool> rejected{false};
        std::atomic<LRESULT> result{0};
        // The owner stages invalidations inside kDetach to avoid a race with
        // queued work being drained before the synchronous sender runs.
        std::thread caller([&] {
            const auto label = le.Detach();
            const auto editor = ee.Detach();
            rejected.store(label == Result::WrongThread && editor == Result::WrongThread);
            result.store(SendMessageW(host->window, kDetach, 0, 0));
            complete.store(true);
        });
        Check(PumpUntil([&] { return complete.load(); }, 5000), "owner detach did not acknowledge");
        caller.join();
        Check(rejected.load(), "foreign-thread detach was not rejected");
        Check(result.load() == kDetached && host->detached, "owner detach not confirmed");
        Check(host->pendingAtDetach, "no posted invalidation observed immediately before detach");
        Check(le.CanRelease() && ee.CanRelease(), "release blocked after detach");
        Check(le.LiveDelegates() == 0 && ee.LiveDelegates() == 0, "delegate still retained");
        for (unsigned i = 0; i < n::count; ++i) {
            auto event = static_cast<Event>(i);
            std::printf("N05 event=%u label_hresult=0x%08lX editor_hresult=0x%08lX\n", i,
                static_cast<unsigned long>(le.Removal(event)),
                static_cast<unsigned long>(ee.Removal(event)));
            Check(SUCCEEDED(le.Removal(event)) && SUCCEEDED(ee.Removal(event)), "removal HRESULT");
        }
        std::puts("PASS N05 synchronous owner-thread detach, HRESULTs and delegate witnesses");
        auto lCounts = host->labelAtDetach, eCounts = host->editorAtDetach;
        beforeWork = host->workAtDetach;
        label.Text(L"after detach"); editor.Text(L"after detach");
        label.Width(220); editor.Width(220);
        panel.Children().Clear(); panel.Children().Append(label); panel.Children().Append(editor);
        PumpFor(500);
        Check(Snapshot(le) == lCounts && Snapshot(ee) == eCounts,
            "raw callback occurred after detach");
        Check(host->workPasses == beforeWork, "deferred work occurred after detach");
        Check(host->labelEarly.calls == host->labelEarlyAtDetach && host->editorEarly.calls == host->editorEarlyAtDetach,
            "early notification after detach");
        Check(le.WrongThread() == 0 && ee.WrongThread() == 0, "callback on wrong thread");
        Check(le.FailedPosts() == 0 && ee.FailedPosts() == 0 && !host->dispatchErrors,
            "transport/dispatch error");
        std::puts("PASS N06 no raw callbacks or deferred work after detach");
        host->labelEvents.reset(); host->editorEvents.reset();
        host->labelControl = nullptr; host->editorControl = nullptr;
        // A detached source must not be kept alive by the event adapter itself.
        {
            c::TextBlock transient;
            auto weak = winrt::make_weak(transient);
            n::NativeElementEvents events(transient, host->window, kWork);
            Check(events.Attach() == Result::Complete, "weak-source attach");
            transient = nullptr;
            Check(PumpUntil([&] { return !weak.get() && !events.LiveDelegates(); }, 5000), "weak source/witnesses did not expire");
            Check(events.Detach() == Result::Complete && events.CanRelease(), "expired weak source detach");
        }
        {
            c::ListView list;
            list.Name(L"DesktopsList"); list.Height(120); list.Width(260);
            list.Items().Append(winrt::box_value(winrt::hstring{L"first"}));
            panel.Children().Append(list);
            Check(PumpUntil([&] { return n::SupportsContainerEvents(list); }, 5000), "supported ListView panel not realized");
            n::NativeListEvents listEvents;
            unsigned changes = 0, unloads = 0;
            Check(listEvents.Attach(list, [&](bool unloaded) noexcept { if (unloaded) ++unloads; else ++changes; }), "list subscribe");
            Check(listEvents.LiveDelegates() == 2, "list witnesses");
            list.Items().Append(winrt::box_value(winrt::hstring{L"second"}));
            Check(PumpUntil([&] { return changes > 0; }, 5000), "container mutation not observed");
            panel.Children().RemoveAtEnd();
            Check(PumpUntil([&] { return unloads > 0; }, 5000), "list unload not observed");
            Check(listEvents.Detach() && !listEvents.LiveDelegates(), "list revoke and witness expiry");
            const auto observed = changes + unloads;
            panel.Children().Append(list); list.Items().Append(winrt::box_value(winrt::hstring{L"third"}));
            PumpFor(250);
            Check(changes + unloads == observed, "list callback after detach");
            panel.Children().RemoveAtEnd();
        }
        island.Content(nullptr); interop = nullptr; island.Close(); host->child = nullptr;
    }
    Check(DestroyWindow(host->window) != FALSE, "DestroyWindow");
    Check(UnregisterClassW(klass, instance) != FALSE, "UnregisterClassW");
    host.reset();
    manager.Close(); manager = nullptr;
    PumpFor(100);
    winrt::uninit_apartment();
    std::puts("PASS N07 private endpoint and XAML host disposed");
    // These cases ran before host disposal; report after successful teardown.
    std::puts("PASS N08 weak source expiry without retained delegates");
    std::puts("PASS N09 narrow ListView container events and revocation");
    recoveryprobe::Run();
    std::puts("PASS NATIVE EVENT PROBE (isolated process only; NOT Explorer qualification)");
}
int main() {
    // On unexpected failures after attachment, unwinding an adapter with live
    // delegates is not a valid recovery. The isolated process is expendable.
    std::set_terminate([] { Fail("exception or unsafe adapter destruction"); });
    try { Run(); return 0; }
    catch (winrt::hresult_error const& e) {
        std::fprintf(stderr, "HRESULT 0x%08lX\n", static_cast<unsigned long>(e.code().value));
        Fail("WinRT failure (see HRESULT)");
    } catch (std::exception const& e) { Fail(e.what()); }
    catch (...) { Fail("unknown exception"); }
}
