#pragma once
#include <algorithm>
#include <cmath>
namespace desktop_scroll {
// Positive wheel delta moves toward the beginning of the horizontal list.
inline double NextOffset(double offset, double extent, double viewport,
                         double delta, double pixelsPerNotch = 160) noexcept {
    if (!std::isfinite(offset) || !std::isfinite(extent) ||
        !std::isfinite(viewport) || !std::isfinite(delta) ||
        !std::isfinite(pixelsPerNotch) || extent < 0 || viewport < 0 ||
        pixelsPerNotch <= 0) return offset;
    const double limit = std::max(0.0, extent - viewport);
    return std::clamp(offset - delta / 120.0 * pixelsPerNotch, 0.0, limit);
}
}
