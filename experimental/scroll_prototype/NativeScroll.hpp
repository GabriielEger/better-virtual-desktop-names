#pragma once
#include "ScrollPolicy.hpp"
#include <winrt/Windows.Devices.Input.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Input.h>
namespace desktop_scroll {
// Experimental adapter. Caller must prove the active Task View root and
// its desktop-list ScrollViewer on the same UI thread before invoking.
// Never call for events originating inside the desktop list or an editor.
inline bool RouteWheel(
    winrt::Windows::UI::Xaml::Controls::ScrollViewer const& viewer,
    winrt::Windows::UI::Xaml::Input::PointerRoutedEventArgs const& args,
    bool taskViewActive, bool overDesktopList, bool editing) noexcept {
    if (!viewer || !args || !taskViewActive || overDesktopList || editing)
        return false;
    try {
        if (args.Handled()) return false;
        auto point = args.GetCurrentPoint(nullptr);
        if (!point || point.PointerDevice().PointerDeviceType() !=
            winrt::Windows::Devices::Input::PointerDeviceType::Mouse) return false;
        const auto delta = point.Properties().MouseWheelDelta();
        if (!delta || point.Properties().IsHorizontalMouseWheel()) return false;
        const auto old = viewer.HorizontalOffset();
        const auto target = NextOffset(old, viewer.ExtentWidth(), viewer.ViewportWidth(), delta);
        if (target == old) return false;
        // Preserve vertical offset and zoom. Disable animation for predictable input.
        if (!viewer.ChangeView(winrt::box_value(target).as<winrt::Windows::Foundation::IReference<double>>(),
                               nullptr, nullptr, true)) return false;
        args.Handled(true);
        return true;
    } catch (...) { return false; }
}
}
