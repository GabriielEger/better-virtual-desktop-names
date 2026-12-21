// Pure, testable native-slot budget. Never use post-application label width.
#ifndef TV3_STABLE_POLICY_HPP
#define TV3_STABLE_POLICY_HPP
#include <algorithm>
#include <cmath>
#include <optional>
namespace tv3stable {
struct Budget {
    double width, height, right;
};
inline double LeftMargin(double native,
                         double custom,
                         bool expand,
                         bool preserve) {
    return expand && !preserve ? custom : native;
}
// Extend only into contiguous columns proved vacant in the title row.
inline int ExtendSpan(int start,
                      int span,
                      int count,
                      unsigned long long blocked) {
    if (start < 0 || start >= count || count > 64 || span < 1)
        return span;
    if (span > count - start)
        return span;
    while (start + span < count && !(blocked & (1ULL << (start + span))))
        ++span;
    return span;
}
inline std::optional<Budget> Slot(double cell,
                                  double row,
                                  double left,
                                  double right,
                                  double top,
                                  double bottom,
                                  double fraction,
                                  double cap) {
    if (!std::isfinite(cell) || !std::isfinite(row) || !std::isfinite(left) ||
        !std::isfinite(right) || !std::isfinite(top) ||
        !std::isfinite(bottom) || !std::isfinite(fraction) ||
        !std::isfinite(cap))
        return {};
    if (cell <= 0 || row <= 0 || left < 0 || right < 0 || top < 0 ||
        bottom < 0 || fraction <= 0 || fraction > 1 || cap < 0)
        return {};
    auto w = std::floor((cell - left - right) * fraction * 4) / 4;
    auto h = std::floor((cap > 0 ? std::min(row - top - bottom, cap)
                                 : row - top - bottom) *
                        4) /
             4;
    if (w < 4 || h < 4)
        return {};
    return Budget{w, h, right};
}
// Bounded requests. A completed control stays idle until a new explicit event.
struct Request {
    bool pending = true;
    unsigned long long expires = 0;
    void Start(unsigned long long now) {
        pending = true;
        expires = now + 1800;
    }
    bool Active(unsigned long long now) {
        if (pending && now >= expires)
            pending = false;
        return pending;
    }
    void Complete() { pending = false; }
};
}  // namespace tv3stable
#endif
