// SPDX-License-Identifier: GPL-3.0-only
#ifndef TV3_SCROLL_POLICY_HPP
#define TV3_SCROLL_POLICY_HPP
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace tv3scroll {
constexpr double kDefaultPixelsPerNotch = 160.0;
constexpr double kMinOffsetChange = 0.01;
constexpr double kWheelUnit = 120.0;
constexpr unsigned kMaxAncestorHops = 64;
constexpr unsigned kMaxScrollDiscoveryAttempts = 6;
constexpr uint64_t kBurstWindowMs = 450;
constexpr unsigned kDefaultWheelScrollLines = 3;
constexpr unsigned kWheelPageScroll = 0xFFFFFFFFu;
constexpr double kMinPixelsPerLine = 48.0;
constexpr double kViewportFractionPerLine = 0.05;
constexpr double kMaxViewportFractionPerNotch = 0.85;

// Match Windows XAML ScrollViewer native wheel distance: ~15% of ViewportWidth
// at the default 3-line setting (5% per line), honoring SPI_GETWHEELSCROLLLINES
// (including WHEEL_PAGESCROLL) with safe lower/upper bounds.
inline double ComputePixelsPerNotch(
    double viewportWidth,
    unsigned wheelScrollLines = kDefaultWheelScrollLines) noexcept {
    if (!std::isfinite(viewportWidth) || viewportWidth <= 0.0)
        return kDefaultPixelsPerNotch;
    if (wheelScrollLines == 0)
        return 0.0;
    const double pageStep =
        std::max(kDefaultPixelsPerNotch, viewportWidth * kMaxViewportFractionPerNotch);
    if (wheelScrollLines == kWheelPageScroll)
        return pageStep;
    const double lines = static_cast<double>(std::min(wheelScrollLines, 100u));
    const double byViewport = viewportWidth * kViewportFractionPerLine * lines;
    const double byFloor = kMinPixelsPerLine * lines;
    return std::min(std::max(byViewport, byFloor), pageStep);
}

struct TargetResult {
    bool move = false;
    double target = 0.0;
};

// Pure deterministic LTR horizontal scroll calculation using the native
// ScrollableWidth span. Positive vertical wheel delta scrolls toward earlier
// desktops (smaller offset); negative scrolls toward later desktops.
inline TargetResult ComputeTarget(double currentOffset,
                                  double scrollableWidth,
                                  double wheelDelta,
                                  double pixelsPerNotch = kDefaultPixelsPerNotch,
                                  bool isRtl = false) noexcept {
    if (isRtl)
        return {false, currentOffset};
    if (!std::isfinite(currentOffset) || !std::isfinite(scrollableWidth) ||
        !std::isfinite(wheelDelta) || !std::isfinite(pixelsPerNotch))
        return {false, currentOffset};
    if (scrollableWidth <= 0.0 || pixelsPerNotch <= 0.0 || wheelDelta == 0.0)
        return {false, currentOffset};
    // Reject transient incoherent samples instead of forcing a repair jump.
    if (currentOffset < -kMinOffsetChange ||
        currentOffset > scrollableWidth + kMinOffsetChange)
        return {false, currentOffset};
    const double base = std::clamp(currentOffset, 0.0, scrollableWidth);
    const double notches = wheelDelta / kWheelUnit;
    const double requested = base - notches * pixelsPerNotch;
    if (!std::isfinite(requested))
        return {false, base};
    const double target = std::clamp(requested, 0.0, scrollableWidth);
    if (std::fabs(target - base) < kMinOffsetChange)
        return {false, base};
    return {true, target};
}

// Compatibility overload for extent/viewport inputs (pure tests and prototype).
inline TargetResult ComputeTargetFromExtent(
    double currentOffset,
    double extentWidth,
    double viewportWidth,
    double wheelDelta,
    double pixelsPerNotch = kDefaultPixelsPerNotch,
    bool isRtl = false) noexcept {
    if (!std::isfinite(extentWidth) || !std::isfinite(viewportWidth) ||
        extentWidth < 0.0 || viewportWidth < 0.0)
        return {false, currentOffset};
    const double span = std::max(0.0, extentWidth - viewportWidth);
    return ComputeTarget(currentOffset, span, wheelDelta, pixelsPerNotch, isRtl);
}

// Minimal bounded per-binding offset reconciliation for rapid wheel bursts
// where native HorizontalOffset readback may lag an accepted ChangeView by
// a frame. Automatically resets on native movement, expiry, or viewer change.
struct BurstState {
    bool hasPending = false;
    double lastObserved = 0.0;
    double lastRequested = 0.0;
    uint64_t lastRequestMs = 0;
};

inline void ResetBurst(BurstState& state) noexcept {
    state = {};
}

inline double EffectiveOffset(BurstState& state,
                              double observedOffset,
                              double scrollableWidth,
                              uint64_t nowMs,
                              double wheelDelta = 0.0,
                              uint64_t windowMs = kBurstWindowMs) noexcept {
    if (!std::isfinite(observedOffset) || !std::isfinite(scrollableWidth) ||
        scrollableWidth <= 0.0) {
        ResetBurst(state);
        return observedOffset;
    }
    if (state.hasPending) {
        const bool expired =
            nowMs < state.lastRequestMs || (nowMs - state.lastRequestMs) > windowMs;
        if (expired || !std::isfinite(state.lastObserved) ||
            !std::isfinite(state.lastRequested)) {
            ResetBurst(state);
            return observedOffset;
        }
        const double lo =
            std::min(state.lastObserved, state.lastRequested) - kMinOffsetChange;
        const double hi =
            std::max(state.lastObserved, state.lastRequested) + kMinOffsetChange;
        // Outside our in-flight animation envelope -> external/native scroll moved it.
        if (observedOffset < lo || observedOffset > hi) {
            ResetBurst(state);
            return observedOffset;
        }
        // Animation already settled at the requested target.
        if (std::fabs(observedOffset - state.lastRequested) < kMinOffsetChange) {
            ResetBurst(state);
            return observedOffset;
        }
        // Reversal mid-animation: once the strip has visibly started moving,
        // reverse from the current visual position instead of continuing forward.
        const double pendingDir = state.lastRequested - state.lastObserved;
        const bool isOpposite =
            std::isfinite(wheelDelta) && wheelDelta != 0.0 &&
            ((pendingDir > 0.0 && wheelDelta > 0.0) ||
             (pendingDir < 0.0 && wheelDelta < 0.0));
        const bool visiblyMoved =
            std::fabs(observedOffset - state.lastObserved) >= kMinOffsetChange;
        if (isOpposite && visiblyMoved) {
            ResetBurst(state);
            return observedOffset;
        }
        return std::clamp(state.lastRequested, 0.0, scrollableWidth);
    }
    return observedOffset;
}

inline void RecordAccepted(BurstState& state,
                           double observedOffset,
                           double acceptedTarget,
                           uint64_t nowMs) noexcept {
    if (!std::isfinite(observedOffset) || !std::isfinite(acceptedTarget)) {
        ResetBurst(state);
        return;
    }
    state.hasPending = true;
    state.lastObserved = observedOffset;
    state.lastRequested = acceptedTarget;
    state.lastRequestMs = nowMs;
}

enum class RouteReject : unsigned {
    None = 0,
    Disabled,
    NotReady,
    Stopping,
    DeliveryStopped,
    StaleGeneration,
    WrongThread,
    InvalidBinding,
    SurfaceInactive,
    InvalidViewer,
    HorizontalDisabled,
    UnsupportedRtl,
    AlreadyHandled,
    OriginNotEligible,
    InDesktopStrip,
    InProtectedControl,
    EditingOrIme,
    DragOrButton,
    ModifierPressed,
    NonMouseDevice,
    HorizontalWheel,
    NoMovement,
};

struct RouteContext {
    bool featureEnabled = false;
    bool modReady = false;
    bool stopping = false;
    bool deliveryStopped = false;
    bool generationCurrent = false;
    bool onOwnerThread = false;
    bool bindingValid = false;
    bool surfaceActive = false;
    bool viewerValid = false;
    bool viewerHorizontalEnabled = false;
    bool isRtl = false;
    bool alreadyHandled = false;
    bool originEligible = false;
    bool inDesktopStrip = false;
    bool inProtectedControl = false;
    bool editingOrIme = false;
    bool buttonOrDragOrCapture = false;
    bool modifierPressed = false;
    bool isMouseDevice = false;
    bool isHorizontalWheel = false;
    double wheelDelta = 0.0;
    double currentOffset = 0.0;
    double scrollableWidth = 0.0;
    double pixelsPerNotch = kDefaultPixelsPerNotch;
};

struct RouteDecision {
    RouteReject reject = RouteReject::None;
    bool shouldRequest = false;
    double target = 0.0;
};

// Normative decision order matching BVDN-SCROLL-SRS-001 §4.2.
inline RouteDecision EvaluateRoute(RouteContext const& ctx) noexcept {
    if (!ctx.featureEnabled) return {RouteReject::Disabled, false, 0.0};
    if (!ctx.modReady) return {RouteReject::NotReady, false, 0.0};
    if (ctx.stopping) return {RouteReject::Stopping, false, 0.0};
    if (ctx.deliveryStopped) return {RouteReject::DeliveryStopped, false, 0.0};
    if (!ctx.generationCurrent) return {RouteReject::StaleGeneration, false, 0.0};
    if (!ctx.onOwnerThread) return {RouteReject::WrongThread, false, 0.0};
    if (!ctx.bindingValid) return {RouteReject::InvalidBinding, false, 0.0};
    if (!ctx.surfaceActive) return {RouteReject::SurfaceInactive, false, 0.0};
    if (!ctx.viewerValid) return {RouteReject::InvalidViewer, false, 0.0};
    if (!ctx.viewerHorizontalEnabled) return {RouteReject::HorizontalDisabled, false, 0.0};
    if (ctx.isRtl) return {RouteReject::UnsupportedRtl, false, 0.0};
    if (ctx.alreadyHandled) return {RouteReject::AlreadyHandled, false, 0.0};
    if (ctx.inDesktopStrip) return {RouteReject::InDesktopStrip, false, 0.0};
    if (ctx.inProtectedControl) return {RouteReject::InProtectedControl, false, 0.0};
    if (!ctx.originEligible) return {RouteReject::OriginNotEligible, false, 0.0};
    if (ctx.editingOrIme) return {RouteReject::EditingOrIme, false, 0.0};
    if (ctx.buttonOrDragOrCapture) return {RouteReject::DragOrButton, false, 0.0};
    if (ctx.modifierPressed) return {RouteReject::ModifierPressed, false, 0.0};
    if (!ctx.isMouseDevice) return {RouteReject::NonMouseDevice, false, 0.0};
    if (ctx.isHorizontalWheel) return {RouteReject::HorizontalWheel, false, 0.0};
    const auto calc = ComputeTarget(ctx.currentOffset, ctx.scrollableWidth,
                                    ctx.wheelDelta, ctx.pixelsPerNotch, ctx.isRtl);
    if (!calc.move) return {RouteReject::NoMovement, false, calc.target};
    return {RouteReject::None, true, calc.target};
}

// Mark PointerRoutedEventArgs::Handled only when our synchronous ChangeView
// request both executed without throwing and was accepted by the ScrollViewer.
inline bool ShouldMarkHandled(bool changeViewSucceeded,
                              bool changeViewAccepted) noexcept {
    return changeViewSucceeded && changeViewAccepted;
}

inline bool AllowScrollDiscovery(bool featureEnabled,
                                 bool generationCurrent,
                                 bool surfaceLoaded,
                                 bool alreadyBound,
                                 unsigned attempts) noexcept {
    return featureEnabled && generationCurrent && surfaceLoaded &&
           !alreadyBound && attempts < kMaxScrollDiscoveryAttempts;
}
}  // namespace tv3scroll
#endif
