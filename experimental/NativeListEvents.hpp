// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "NativeElementEvents.hpp"
namespace tv3events::native {
// The event is documented only for these two virtualization panels. Unknown
// templates must keep the root discovery fallback instead of silently losing it.
inline bool SupportsContainerEvents(c::ListView const& list) {
    if (!list || !list.IsLoaded()) return false;
    auto panel = list.ItemsPanelRoot();
    return panel && (panel.try_as<c::ItemsStackPanel>() || panel.try_as<c::ItemsWrapGrid>());
}
class NativeListEvents {
    OwnerThread owner_;
    winrt::weak_ref<c::ListView> source_;
    CallbackWitness<2> witnesses_;
    std::optional<winrt::event_token> content_, unloaded_;
    bool attached_ = false;
public:
    unsigned LiveDelegates() const noexcept { return witnesses_.Live(); }
    bool Matches(c::ListView const& list) const {
        return attached_ && owner_.Current() && source_.get() == list && SupportsContainerEvents(list);
    }
    template<class Notify>
    bool Attach(c::ListView const& list, Notify notify) noexcept {
        try {
            if (!owner_.Current() || content_ || unloaded_ || witnesses_.Live() || !SupportsContainerEvents(list)) return false;
            source_ = winrt::make_weak(list);
            auto a = witnesses_.New(0);
            content_ = list.ContainerContentChanging(
                [notify, a](c::ListViewBase const&, c::ContainerContentChangingEventArgs const&) noexcept {
                    (void)a; notify(false);
                });
            auto b = witnesses_.New(1);
            unloaded_ = list.Unloaded(x::RoutedEventHandler{
                [notify, b](auto const&, auto const&) noexcept { (void)b; notify(true); }});
            attached_ = true;
            return true;
        } catch (...) { return false; }
    }
    bool Detach() noexcept {
        if (!owner_.Current()) return false;
        attached_ = false;
        try {
            if (auto list = source_.get()) {
                if (content_) list.ContainerContentChanging(*content_);
                if (unloaded_) list.Unloaded(*unloaded_);
            }
            if (witnesses_.Live()) return false;
            content_.reset(); unloaded_.reset(); source_ = {};
            return true;
        } catch (...) { return false; }
    }
};
} // namespace tv3events::native
