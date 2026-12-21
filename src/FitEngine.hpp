// SPDX-License-Identifier: GPL-3.0-only
// Pure policy module. Inlined by build.py for Windhawk's single-file compiler.
#ifndef TV3_FIT_ENGINE_HPP
#define TV3_FIT_ENGINE_HPP
#include <algorithm>
#include <cmath>
#include <limits>
namespace tv3fit {
enum class Stage { Normal = 1, SingleShrink, WrapNormal, WrapShrink, Overflow };
struct Policy {
    bool singleShrink = true, wrap = true, wrapShrink = true;
    int maxLines = 2;
    double singlePercent = 12.5, wrapPercent = 20.0, minimum = 9.0, step = .25;
};
struct Result {
    Stage stage;
    double font;
    int lines;
    bool wrap;
    bool overflow;
};
inline double clamp(double n, double lo, double hi) {
    return std::min(hi, std::max(lo, n));
}
// Single-line fitting is a horizontal decision: native vertical geometry is
// retained. Wrapping must fit both the complete text and the row/line budget.
inline bool MeasuredFits(double measuredWidth,
                         double measuredHeight,
                         double width,
                         double height,
                         double lineLimit,
                         bool wrap) {
    return std::isfinite(measuredWidth) && std::isfinite(measuredHeight) &&
           measuredWidth <= width + .1 &&
           (!wrap || measuredHeight <= std::min(height, lineLimit) + .1);
}
// Fit is a callback: bool(font, line limit, wrap). It must measure untruncated text.
// Test every descending step (rather than assuming monotonic wrap geometry),
// including the exact configured floor. At most 512 probes per shrink stage.
template <class Fit>
Result Choose(double normal, Policy p, Fit fits) {
    if (!std::isfinite(normal) || normal <= 0)
        normal = 12;
    p.maxLines = std::clamp(p.maxLines, 1, 3);
    p.step = clamp(p.step, .25, 2);
    auto floorFor = [&](double percent) {
        return std::min(normal,
                        std::max(clamp(p.minimum, 4, 72),
                                 normal * (1 - clamp(percent, 0, 50) / 100)));
    };
    const double singleFloor = floorFor(p.singlePercent),
                 wrapFloor = floorFor(p.wrapPercent);
    if (fits(normal, 1, false))
        return {Stage::Normal, normal, 1, false, false};
    auto shrink = [&](double floor, int lines, bool wrap,
                      Stage stage) -> Result {
        double f = normal;
        for (int i = 0; i < 512 && f > floor + 1e-7; ++i) {
            f = std::max(floor, normal - (i + 1) * p.step);
            if (fits(f, lines, wrap))
                return {stage, f, lines, wrap, false};
        }
        return {Stage::Overflow, floor, lines, wrap, true};
    };
    if (p.singleShrink && singleFloor < normal) {
        auto candidate = shrink(singleFloor, 1, false, Stage::SingleShrink);
        if (!candidate.overflow)
            return candidate;
    }
    if (p.maxLines > 1 && p.wrap) {
        // Crucial: restart at normal size, never carry the single-line reduction over.
        if (fits(normal, p.maxLines, true))
            return {Stage::WrapNormal, normal, p.maxLines, true, false};
    }
    if (p.maxLines > 1 && p.wrapShrink) {
        if (!p.wrap && fits(normal, p.maxLines, true))
            return {Stage::WrapNormal, normal, p.maxLines, true, false};
        if (wrapFloor < normal) {
            auto candidate =
                shrink(wrapFloor, p.maxLines, true, Stage::WrapShrink);
            if (!candidate.overflow)
                return candidate;
        }
    }
    // A reduction is only justified when it makes the entire name fit.
    // Otherwise keep normal size and allow ellipsis/tooltip. Wrapping remains
    // available only if the profile permits a wrapping stage.
    const bool overflowWrap = p.maxLines > 1 && (p.wrap || p.wrapShrink);
    return {Stage::Overflow, normal, overflowWrap ? p.maxLines : 1,
            overflowWrap, true};
}
}  // namespace tv3fit
#endif
