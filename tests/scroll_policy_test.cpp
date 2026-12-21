// SPDX-License-Identifier: GPL-3.0-only
// Portable tests SCROLL-P01..P07 against the exact production tv3scroll policy.
#include "../src/ScrollPolicy.hpp"
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>

using namespace tv3scroll;

static bool Near(double a, double b, double tol = 1e-6) {
    return std::fabs(a - b) <= tol;
}

static RouteContext MakeEligibleContext() {
    RouteContext ctx{};
    ctx.featureEnabled = true;
    ctx.modReady = true;
    ctx.stopping = false;
    ctx.deliveryStopped = false;
    ctx.generationCurrent = true;
    ctx.onOwnerThread = true;
    ctx.bindingValid = true;
    ctx.surfaceActive = true;
    ctx.viewerValid = true;
    ctx.viewerHorizontalEnabled = true;
    ctx.isRtl = false;
    ctx.alreadyHandled = false;
    ctx.originEligible = true;
    ctx.inDesktopStrip = false;
    ctx.inProtectedControl = false;
    ctx.editingOrIme = false;
    ctx.buttonOrDragOrCapture = false;
    ctx.modifierPressed = false;
    ctx.isMouseDevice = true;
    ctx.isHorizontalWheel = false;
    ctx.wheelDelta = -120.0;
    ctx.currentOffset = 200.0;
    ctx.scrollableWidth = 600.0;
    ctx.pixelsPerNotch = kDefaultPixelsPerNotch;
    return ctx;
}

int main() {
    // SCROLL-P01: exact numeric samples
    {
        auto r1 = ComputeTarget(200.0, 600.0, 120.0);
        assert(r1.move && Near(r1.target, 40.0));
        auto r2 = ComputeTarget(200.0, 600.0, -120.0);
        assert(r2.move && Near(r2.target, 360.0));
        auto r3 = ComputeTarget(200.0, 600.0, 60.0);
        assert(r3.move && Near(r3.target, 120.0));
        auto r4 = ComputeTarget(200.0, 600.0, -30.0);
        assert(r4.move && Near(r4.target, 240.0));
        auto r5 = ComputeTarget(200.0, 600.0, -1.0);
        assert(r5.move && Near(r5.target, 200.0 + 160.0 / 120.0, 1e-9));
        // Compatibility extent/viewport overload
        auto re = ComputeTargetFromExtent(200.0, 1000.0, 400.0, 120.0);
        assert(re.move && Near(re.target, 40.0));
    }

    // SCROLL-P02: clamps, oversized deltas, zero delta, zero overflow, boundary no-op
    {
        auto cStart = ComputeTarget(200.0, 600.0, 1200.0);
        assert(cStart.move && Near(cStart.target, 0.0));
        auto cEnd = ComputeTarget(200.0, 600.0, -1200.0);
        assert(cEnd.move && Near(cEnd.target, 600.0));
        auto cClamp = ComputeTarget(580.0, 600.0, -120.0);
        assert(cClamp.move && Near(cClamp.target, 600.0));
        auto atStart = ComputeTarget(0.0, 600.0, 120.0);
        assert(!atStart.move && Near(atStart.target, 0.0));
        auto atEnd = ComputeTarget(600.0, 600.0, -120.0);
        assert(!atEnd.move && Near(atEnd.target, 600.0));
        auto zeroDelta = ComputeTarget(200.0, 600.0, 0.0);
        assert(!zeroDelta.move);
        auto noOverflow = ComputeTarget(0.0, 0.0, -120.0);
        assert(!noOverflow.move);
        auto extentFits = ComputeTargetFromExtent(0.0, 100.0, 400.0, -120.0);
        assert(!extentFits.move);
        auto rtlRefused = ComputeTarget(200.0, 600.0, -120.0, 160.0, true);
        assert(!rtlRefused.move);
    }

    // SCROLL-P03: invalid NaN/Inf, negative limit, out-of-range offset, bad speed, INT_MIN/INT_MAX
    {
        const double qnan = std::numeric_limits<double>::quiet_NaN();
        const double inf = std::numeric_limits<double>::infinity();
        assert(!ComputeTarget(qnan, 600.0, -120.0).move);
        assert(!ComputeTarget(200.0, qnan, -120.0).move);
        assert(!ComputeTarget(200.0, 600.0, qnan).move);
        assert(!ComputeTarget(200.0, 600.0, -120.0, qnan).move);
        assert(!ComputeTarget(inf, 600.0, -120.0).move);
        assert(!ComputeTarget(200.0, inf, -120.0).move);
        assert(!ComputeTarget(200.0, 600.0, inf).move);
        assert(!ComputeTarget(200.0, 600.0, -inf).move);
        assert(!ComputeTarget(200.0, 600.0, -120.0, inf).move);
        assert(!ComputeTarget(200.0, -10.0, -120.0).move);
        assert(!ComputeTarget(-5.0, 600.0, -120.0).move);
        assert(!ComputeTarget(605.0, 600.0, 120.0).move);
        assert(!ComputeTarget(200.0, 600.0, -120.0, 0.0).move);
        assert(!ComputeTarget(200.0, 600.0, -120.0, -160.0).move);
        auto minDelta = ComputeTarget(200.0, 600.0, static_cast<double>(INT_MIN));
        assert(minDelta.move && Near(minDelta.target, 600.0));
        auto maxDelta = ComputeTarget(200.0, 600.0, static_cast<double>(INT_MAX));
        assert(maxDelta.move && Near(maxDelta.target, 0.0));
        auto hugeSpan = ComputeTarget(1e9, 1e12, -120.0);
        assert(hugeSpan.move && Near(hugeSpan.target, 1e9 + 160.0));
    }

    // SCROLL-P04: seeded property checks (5000 cases, seed=0x5C0112026ULL)
    {
        std::mt19937_64 rng(0x5C0112026ULL);
        std::uniform_real_distribution<double> spanDist(1.0, 50000.0);
        std::uniform_real_distribution<double> fracDist(0.0, 1.0);
        std::uniform_real_distribution<double> deltaDist(-2400.0, 2400.0);
        for (int i = 0; i < 5000; ++i) {
            const double span = spanDist(rng);
            const double offset = fracDist(rng) * span;
            const double delta = deltaDist(rng);
            const auto r1 = ComputeTarget(offset, span, delta);
            const auto r2 = ComputeTarget(offset, span, delta);
            assert(r1.move == r2.move && Near(r1.target, r2.target, 0.0));
            if (r1.move) {
                assert(std::isfinite(r1.target));
                assert(r1.target >= 0.0 && r1.target <= span);
                if (delta > 0.0) assert(r1.target < offset);
                if (delta < 0.0) assert(r1.target > offset);
            } else {
                assert(Near(r1.target, offset, 1e-9));
            }
        }
    }

    // SCROLL-P05: fine-delta sequence and direction reversal
    {
        double pos = 200.0;
        for (int i = 0; i < 4; ++i) {
            auto r = ComputeTarget(pos, 600.0, -30.0);
            assert(r.move);
            pos = r.target;
        }
        assert(Near(pos, 360.0));
        for (int i = 0; i < 4; ++i) {
            auto r = ComputeTarget(pos, 600.0, 30.0);
            assert(r.move);
            pos = r.target;
        }
        assert(Near(pos, 200.0));
    }

    // SCROLL-P06: complete routing decision table + ShouldMarkHandled
    {
        auto ok = EvaluateRoute(MakeEligibleContext());
        assert(ok.reject == RouteReject::None && ok.shouldRequest && Near(ok.target, 360.0));

        auto checkReject = [](auto mutate, RouteReject expected) {
            auto ctx = MakeEligibleContext();
            mutate(ctx);
            auto d = EvaluateRoute(ctx);
            assert(d.reject == expected && !d.shouldRequest);
        };
        checkReject([](auto& c) { c.featureEnabled = false; }, RouteReject::Disabled);
        checkReject([](auto& c) { c.modReady = false; }, RouteReject::NotReady);
        checkReject([](auto& c) { c.stopping = true; }, RouteReject::Stopping);
        checkReject([](auto& c) { c.deliveryStopped = true; }, RouteReject::DeliveryStopped);
        checkReject([](auto& c) { c.generationCurrent = false; }, RouteReject::StaleGeneration);
        checkReject([](auto& c) { c.onOwnerThread = false; }, RouteReject::WrongThread);
        checkReject([](auto& c) { c.bindingValid = false; }, RouteReject::InvalidBinding);
        checkReject([](auto& c) { c.surfaceActive = false; }, RouteReject::SurfaceInactive);
        checkReject([](auto& c) { c.viewerValid = false; }, RouteReject::InvalidViewer);
        checkReject([](auto& c) { c.viewerHorizontalEnabled = false; }, RouteReject::HorizontalDisabled);
        checkReject([](auto& c) { c.isRtl = true; }, RouteReject::UnsupportedRtl);
        checkReject([](auto& c) { c.alreadyHandled = true; }, RouteReject::AlreadyHandled);
        checkReject([](auto& c) { c.inDesktopStrip = true; }, RouteReject::InDesktopStrip);
        checkReject([](auto& c) { c.inProtectedControl = true; }, RouteReject::InProtectedControl);
        checkReject([](auto& c) { c.originEligible = false; }, RouteReject::OriginNotEligible);
        checkReject([](auto& c) { c.editingOrIme = true; }, RouteReject::EditingOrIme);
        checkReject([](auto& c) { c.buttonOrDragOrCapture = true; }, RouteReject::DragOrButton);
        checkReject([](auto& c) { c.modifierPressed = true; }, RouteReject::ModifierPressed);
        checkReject([](auto& c) { c.isMouseDevice = false; }, RouteReject::NonMouseDevice);
        checkReject([](auto& c) { c.isHorizontalWheel = true; }, RouteReject::HorizontalWheel);
        checkReject([](auto& c) { c.scrollableWidth = 0.0; }, RouteReject::NoMovement);
        checkReject([](auto& c) { c.currentOffset = 600.0; c.wheelDelta = -120.0; }, RouteReject::NoMovement);

        assert(ShouldMarkHandled(true, true));
        assert(!ShouldMarkHandled(true, false));
        assert(!ShouldMarkHandled(false, true));
        assert(!ShouldMarkHandled(false, false));
    }

    // SCROLL-P07: rapid burst with delayed readback, smooth in-flight animation,
    // mid-flight reversal, external native move, expiry, reset
    {
        BurstState burst{};
        // First notch at t=1000: observed=200 -> target=360
        double eff1 = EffectiveOffset(burst, 200.0, 600.0, 1000, -120.0);
        auto d1 = ComputeTarget(eff1, 600.0, -120.0);
        assert(d1.move && Near(d1.target, 360.0));
        RecordAccepted(burst, 200.0, d1.target, 1000);

        // Second notch at t=1020 while HorizontalOffset still reads 200 -> accumulates to 520
        double eff2 = EffectiveOffset(burst, 200.0, 600.0, 1020, -120.0);
        assert(Near(eff2, 360.0));
        auto d2 = ComputeTarget(eff2, 600.0, -120.0);
        assert(d2.move && Near(d2.target, 520.0));
        RecordAccepted(burst, 200.0, d2.target, 1020);

        // Reversal at t=1030 while readback still 200 (not visibly moved yet) -> reverses from 520 back to 360
        double eff3 = EffectiveOffset(burst, 200.0, 600.0, 1030, 120.0);
        assert(Near(eff3, 520.0));
        auto d3 = ComputeTarget(eff3, 600.0, 120.0);
        assert(d3.move && Near(d3.target, 360.0));
        RecordAccepted(burst, 200.0, d3.target, 1030);

        // Native scroll moves observed offset outside [200, 360] to 100 at t=1040 -> burst resets automatically
        double eff4 = EffectiveOffset(burst, 100.0, 600.0, 1040, -120.0);
        assert(Near(eff4, 100.0) && !burst.hasPending);

        // Smooth animation in-flight: 100 -> 260, at t=2050 observed=145 (partway) + same direction -> continues from 260 -> 420
        RecordAccepted(burst, 100.0, 260.0, 2000);
        double effAnim = EffectiveOffset(burst, 145.0, 600.0, 2050, -120.0);
        assert(Near(effAnim, 260.0));
        auto dAnim = ComputeTarget(effAnim, 600.0, -120.0);
        assert(dAnim.move && Near(dAnim.target, 420.0));
        RecordAccepted(burst, 145.0, dAnim.target, 2050);

        // Smooth animation reversal mid-flight after visible movement: observed=210 (partway in [145, 420]) + opposite direction (+120) -> anchors at 210 -> 50
        double effRev = EffectiveOffset(burst, 210.0, 600.0, 2090, 120.0);
        assert(Near(effRev, 210.0) && !burst.hasPending);
        auto dRev = ComputeTarget(effRev, 600.0, 120.0);
        assert(dRev.move && Near(dRev.target, 50.0));

        // Expiry after windowMs (450ms) resets to observed offset
        RecordAccepted(burst, 100.0, 260.0, 3000);
        double eff5 = EffectiveOffset(burst, 100.0, 600.0, 3500, -120.0);
        assert(Near(eff5, 100.0) && !burst.hasPending);
    }

    // Native wheel step calculation (ViewportWidth + SPI_GETWHEELSCROLLLINES)
    {
        const double qnan = std::numeric_limits<double>::quiet_NaN();
        assert(Near(ComputePixelsPerNotch(1920.0, 3), 288.0));
        assert(Near(ComputePixelsPerNotch(1280.0, 3), 192.0));
        assert(Near(ComputePixelsPerNotch(800.0, 3), 144.0));
        assert(Near(ComputePixelsPerNotch(1920.0, 6), 576.0));
        assert(Near(ComputePixelsPerNotch(1920.0, 0), 0.0));
        assert(Near(ComputePixelsPerNotch(1920.0, kWheelPageScroll), 1920.0 * 0.85));
        assert(Near(ComputePixelsPerNotch(0.0, 3), kDefaultPixelsPerNotch));
        assert(Near(ComputePixelsPerNotch(qnan, 3), kDefaultPixelsPerNotch));
    }

    // Discovery budget policy
    {
        assert(AllowScrollDiscovery(true, true, true, false, 0));
        assert(AllowScrollDiscovery(true, true, true, false, kMaxScrollDiscoveryAttempts - 1));
        assert(!AllowScrollDiscovery(true, true, true, false, kMaxScrollDiscoveryAttempts));
        assert(!AllowScrollDiscovery(false, true, true, false, 0));
        assert(!AllowScrollDiscovery(true, false, true, false, 0));
        assert(!AllowScrollDiscovery(true, true, false, false, 0));
        assert(!AllowScrollDiscovery(true, true, true, true, 0));
    }

    std::cout << "PASS SCROLL-P01..P07: exact arithmetic, bounds, NaN/Inf, 5000 seeded properties, fine deltas, full decision table, burst reconciliation\n";
}
