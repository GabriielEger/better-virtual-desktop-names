// SPDX-License-Identifier: GPL-3.0-only
// Native element-event adapter. Optional owner-only early notification; deferred fallback always retained.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
// Win32 defines GetCurrentTime; XAML animation projections use that name.
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include "ElementEvents.hpp"
#include "DeferredEvents.hpp"
#include "CallbackWitness.hpp"
#include <array>
#include <atomic>
#include <memory>
#include <stdexcept>

namespace tv3events::native {
namespace x = winrt::Windows::UI::Xaml;
namespace c = x::Controls;
namespace f = winrt::Windows::Foundation;
constexpr unsigned count = static_cast<unsigned>(Event::Count);
constexpr auto Bit(Event e) noexcept { return 1u << static_cast<unsigned>(e); }

// A live handle prevents a recycled thread ID from masquerading as our owner.
// This type is constructed on the owner thread, not inferred from an HWND.
class OwnerThread {
    const DWORD tid_ = GetCurrentThreadId();
    winrt::handle thread_ {OpenThread(SYNCHRONIZE | THREAD_QUERY_LIMITED_INFORMATION,
                                    FALSE, tid_)};
public:
    OwnerThread() {
        if (!thread_) winrt::throw_last_error();
        if (!Current()) throw std::runtime_error("invalid owner thread");
    }
    Owner Id() const noexcept { return tid_; }
    bool Current() const noexcept {
        return thread_ && GetCurrentThreadId() == tid_ &&
            GetThreadId(thread_.get()) == tid_ &&
            GetProcessIdOfThread(thread_.get()) == GetCurrentProcessId() &&
            WaitForSingleObject(thread_.get(), 0) == WAIT_TIMEOUT;
    }
    bool Owns(HWND hwnd) const noexcept {
        DWORD pid = 0;
        return Current() && hwnd && GetWindowThreadProcessId(hwnd, &pid) == tid_ &&
            pid == GetCurrentProcessId();
    }
};

// Private owner HWND transport. Posts carry no pointers.
using EarlyNotify = void (*)(HWND, Event, void*) noexcept;
struct State {
    const OwnerThread owner;
    const HWND endpoint;
    const UINT message;
    const EarlyNotify early;
    void* const cookie;
    const std::atomic<bool>* const deliveryStopped;
    ElementEvents ledger{owner.Id()};
    DeferredEvents queue;
#ifdef TVPRO_PROBE_DIAGNOSTICS
    std::array<std::atomic<unsigned>, count> calls{};
    std::atomic<unsigned> wrongThread{0};
    unsigned failedPosts = 0;
#endif
    explicit State(HWND hwnd, UINT msg, EarlyNotify notify = nullptr, void* context = nullptr,
                   const std::atomic<bool>* stopped = nullptr)
        : endpoint(hwnd), message(msg), early(notify), cookie(context), deliveryStopped(stopped) {
        if (!owner.Owns(hwnd) || msg < WM_APP || msg > 0xBFFF)
            throw std::invalid_argument("private owner HWND/message required");
    }
    bool DeliveryStopped() const noexcept { return deliveryStopped && deliveryStopped->load(); }
    bool Post() noexcept {
        if (DeliveryStopped()) return false;
        const bool ok = owner.Owns(endpoint) &&
                        PostMessageW(endpoint, message, 0, 0) != FALSE;
#ifdef TVPRO_PROBE_DIAGNOSTICS
        if (!ok) ++failedPosts;
#endif
        return ok;
    }
    void Notify(Event event) noexcept {
        if (DeliveryStopped()) return;
#ifdef TVPRO_PROBE_DIAGNOSTICS
        ++calls[static_cast<unsigned>(event)];
#endif
        if (!owner.Current()) {
#ifdef TVPRO_PROBE_DIAGNOSTICS
            ++wrongThread;
#endif
            return;
        }
        ledger.Dispatch(owner.Id(), [&] {
            queue.Invalidate(Bit(event), [&] { return Post(); });
            // Never bypass the deferred fallback or the owner/ledger gate.
            // Host may run only a bounded, target-specific early operation.
            if (early && event != Event::Unloaded) early(endpoint, event, cookie);
        });
    }
};

// Query the SDK-defined interface, not a private implementation pointer or
// guessed slot. C++/WinRT projected event removals can be noexcept/void; the
// generated ABI returns HRESULT. Resolve the source only on its owner; do
// not prolong the lifetime of a control through event subscriptions.
template<class Interface>
auto Abi(Interface const& value) noexcept {
    using AbiType = typename winrt::impl::abi<Interface>::type;
    return reinterpret_cast<AbiType*>(winrt::get_abi(value));
}

class NativeElementEvents {
    std::shared_ptr<State> state_;
    winrt::weak_ref<x::FrameworkElement> element_;
    bool editor_ = false;
    CallbackWitness<count> witnesses_;
#ifdef TVPRO_PROBE_DIAGNOSTICS
    std::array<HRESULT, count> removal_{};
#endif
public:
    NativeElementEvents(x::FrameworkElement const& element, HWND endpoint, UINT msg,
                        EarlyNotify early = nullptr, void* cookie = nullptr,
                        const std::atomic<bool>* deliveryStopped = nullptr)
        : state_(std::make_shared<State>(endpoint, msg, early, cookie, deliveryStopped)),
          element_(winrt::make_weak(element)) {
        if (!element || !element.Dispatcher().HasThreadAccess())
            throw std::invalid_argument("element must belong to the owner apartment");
        editor_ = static_cast<bool>(element.try_as<c::TextBox>());
        if (!editor_ && !element.try_as<c::TextBlock>())
            throw std::invalid_argument("only TextBlock/TextBox supported");
#ifdef TVPRO_PROBE_DIAGNOSTICS
        removal_.fill(E_PENDING);
#endif
    }
    NativeElementEvents(NativeElementEvents const&) = delete;
    NativeElementEvents& operator=(NativeElementEvents const&) = delete;

private:
    friend class tv3events::ElementEvents;
    // Backend for ElementEvents. Each handler retains shared callback state,
    // never a raw pointer to this adapter. A weak lifetime witness exposes
    // retained delegates even after reported successful token revocation.
    Token Register(Event e) {
        if (!state_->owner.Current()) throw std::logic_error("wrong thread");
        auto element = element_.get();
        if (!element) throw std::logic_error("event source expired");
        auto life = witnesses_.New(static_cast<unsigned>(e));
        auto state = state_;
        switch (e) {
        case Event::Loaded:
            return element.Loaded(x::RoutedEventHandler{
                [state, life](f::IInspectable const&, x::RoutedEventArgs const&) noexcept {
                    (void)life; state->Notify(Event::Loaded);
                }}).value;
        case Event::SizeChanged:
            return element.SizeChanged(x::SizeChangedEventHandler{
                [state, life](f::IInspectable const&, x::SizeChangedEventArgs const&) noexcept {
                    (void)life; state->Notify(Event::SizeChanged);
                }}).value;
        case Event::Text:
            if (editor_) {
                auto box = element.as<c::TextBox>();
                return box.TextChanged(c::TextChangedEventHandler{
                    [state, life](f::IInspectable const&, c::TextChangedEventArgs const&) noexcept {
                        (void)life; state->Notify(Event::Text);
                    }}).value;
            }
            return element.RegisterPropertyChangedCallback(c::TextBlock::TextProperty(),
                x::DependencyPropertyChangedCallback{
                    [state, life](x::DependencyObject const&, x::DependencyProperty const&) noexcept {
                        (void)life; state->Notify(Event::Text);
                    }});
        case Event::Unloaded:
            return element.Unloaded(x::RoutedEventHandler{
                [state, life](f::IInspectable const&, x::RoutedEventArgs const&) noexcept {
                    (void)life; state->Notify(Event::Unloaded);
                }}).value;
        default: throw std::invalid_argument("event");
        }
    }
    bool Revoke(Event e, Token value) noexcept {
        if (!state_->owner.Current()) return false;
        try {
            auto element = element_.get();
            if (!element) return !witnesses_.Live();
            auto framework = element.as<x::IFrameworkElement>();
            const winrt::event_token token{value};
            HRESULT hr = E_INVALIDARG;
            switch (e) {
            case Event::Loaded: hr = Abi(framework)->remove_Loaded(token); break;
            case Event::SizeChanged: hr = Abi(framework)->remove_SizeChanged(token); break;
            case Event::Unloaded: hr = Abi(framework)->remove_Unloaded(token); break;
            case Event::Text:
                if (editor_) {
                    auto editor = element.as<c::ITextBox>();
                    hr = Abi(editor)->remove_TextChanged(token);
                } else {
                    auto dependency = element.as<x::IDependencyObject2>();
                    auto property = c::TextBlock::TextProperty();
                    hr = Abi(dependency)->UnregisterPropertyChangedCallback(winrt::get_abi(property), value);
                }
                break;
            default: return false;
            }
#ifdef TVPRO_PROBE_DIAGNOSTICS
            removal_[static_cast<unsigned>(e)] = hr;
#endif
            return SUCCEEDED(hr);
        } catch (...) { return false; }
    }
public:
    Result Attach() noexcept {
        if (!state_->owner.Current()) return Result::WrongThread;
        const auto result = state_->ledger.Attach(state_->owner.Id(), *this);
        if (result == Result::Complete && witnesses_.Live() != count) {
            const auto rollback = Detach();
            return rollback == Result::Complete ? Result::Failed : rollback;
        }
        if (result != Result::Complete && result != Result::Busy && witnesses_.Live())
            return Result::Outstanding;
        return result;
    }
    Result Detach() noexcept {
        if (!state_->owner.Current()) return Result::WrongThread;
        state_->ledger.RequestStop();
        state_->queue.Stop();
        if (state_->queue.Busy()) return Result::Busy;
        const auto result = state_->ledger.Detach(state_->owner.Id(), *this);
        if (result != Result::Complete) return result;
        return witnesses_.Live() ? Result::Outstanding : Result::Complete;
    }
    template<class Update>
    bool Drain(Update&& update) noexcept {
        if (!state_->owner.Current()) return false;
        return state_->queue.Drain(std::forward<Update>(update), [&] { return state_->Post(); });
    }
    bool RetryPost() noexcept {
        return state_->owner.Current() && state_->queue.Retry([&] { return state_->Post(); });
    }
    bool CanRelease() const noexcept {
        return state_->owner.Current() && !state_->queue.Busy() &&
               !state_->queue.Posted() && !state_->queue.Pending() &&
               state_->ledger.CanRelease(state_->owner.Id()) && !witnesses_.Live();
    }
    unsigned LiveDelegates() const noexcept { return witnesses_.Live(); }
#ifdef TVPRO_PROBE_DIAGNOSTICS
    bool HasPostedWork() const noexcept {
        return state_->owner.Current() && state_->queue.Posted() &&
               state_->queue.Pending() != 0;
    }
    unsigned Calls(Event e) const noexcept { return state_->calls[static_cast<unsigned>(e)].load(); }
    unsigned WrongThread() const noexcept { return state_->wrongThread.load(); }
    unsigned FailedPosts() const noexcept { return state_->owner.Current() ? state_->failedPosts : 0; }
    HRESULT Removal(Event e) const noexcept { return removal_[static_cast<unsigned>(e)]; }
#endif
};
} // namespace tv3events::native
