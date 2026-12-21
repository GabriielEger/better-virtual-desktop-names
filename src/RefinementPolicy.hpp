// SPDX-License-Identifier: GPL-3.0-only
#ifndef TV3_REFINEMENT_POLICY_HPP
#define TV3_REFINEMENT_POLICY_HPP
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
namespace tv3refine {
constexpr size_t maxText = 4096;
constexpr size_t cacheUnits = 65536;
constexpr size_t cacheEntries = 256;
inline double Decimal(const wchar_t* raw,
                      double fallback,
                      double low,
                      double high) noexcept {
    if (!raw)
        return fallback;
    double value = 0., scale = 1.;
    bool sep = false, digit = false;
    auto p = raw;
    size_t count = 0;
    while (*p == L' ' || *p == L'\t') {
        if (++count > 128)
            return fallback;
        ++p;
    }
    for (; *p; ++p) {
        if (++count > 128)
            return fallback;
        if (*p >= L'0' && *p <= L'9') {
            digit = true;
            if (sep) {
                scale *= .1;
                value += (*p - L'0') * scale;
            } else
                value = value * 10 + (*p - L'0');
            if (!std::isfinite(value))
                return fallback;
        } else if ((*p == L'.' || *p == L',') && !sep)
            sep = true;
        else if (*p == L' ' || *p == L'\t') {
            while (*p == L' ' || *p == L'\t') {
                if (++count > 128)
                    return fallback;
                ++p;
            }
            if (*p)
                return fallback;
            break;
        } else
            return fallback;
    }
    return digit ? std::clamp(value, low, high) : fallback;
}
struct Environment {
    const void* root{};
    const void* grid{};
    const void* card{};
    double width{}, height{}, dpi{};
    bool Valid() const noexcept {
        return root && grid && card && std::isfinite(width) &&
               std::isfinite(height) && std::isfinite(dpi) && width > 0 &&
               height > 0 && dpi > 0;
    }
    bool Same(Environment const& o) const noexcept {
        return root == o.root && grid == o.grid && card == o.card &&
               std::abs(width - o.width) < 1. &&
               std::abs(height - o.height) < 1. && std::abs(dpi - o.dpi) < .001;
    }
};
// Observe only during a bounded request. Never use fitted label dimensions.
struct EnvironmentChange {
    std::optional<Environment> pending;
    unsigned long long since{};
    bool Confirm(Environment const& original,
                 Environment const& current,
                 unsigned long long now) noexcept {
        if (!current.Valid() || original.Same(current)) {
            pending.reset();
            return false;
        }
        if (!pending || !pending->Same(current)) {
            pending = current;
            since = now;
            return false;
        }
        return now - since >= 100;
    }
};
// Cooperative limits for deferred root discovery. Pure scheduling state;
// XAML identity and thread ownership are verified separately by the adapter.
struct RootBudget {
    unsigned epoch{}, admitted{}, searches{};
    void Sync(unsigned current) noexcept {
        if (epoch != current) { epoch = current; admitted = searches = 0; }
    }
    bool Admit(unsigned current, bool showThread) noexcept {
        Sync(current);
        if (admitted >= (showThread ? 8u : 4u)) return false;
        ++admitted;
        return true;
    }
    bool Search(unsigned current, bool showThread) noexcept {
        Sync(current);
        if (searches >= (showThread ? 12u : 6u)) return false;
        ++searches;
        return true;
    }
};
// Distinguish a new mismatch from the same failed observation, without
// retaining oversized names. Exact equality is used for measurable names.
template <class Text>
struct TextObservation {
    std::optional<Text> last;
    size_t length{};
    bool mismatch = false;
    void Reset() noexcept { last.reset(); mismatch = false; }
    bool Changed(Text const& text, bool matchesApplied) {
        if (matchesApplied) { Reset(); return false; }
        const auto size = text.size();
        if (mismatch && length == size &&
            (size > maxText || (last && *last == text))) return false;
        if (size <= maxText) last = text;
        else last.reset();
        length = size;
        mismatch = true;
        return true;
    }
};
constexpr bool SafeRestoreLimit(int original,
                                size_t units,
                                bool focused) noexcept {
    return !focused || original <= 0 || units <= static_cast<size_t>(original);
}
constexpr bool VerifyCurrent(unsigned applied,
                             unsigned current,
                             bool textEqual) noexcept {
    return applied == current && textEqual;
}
// Two positive readbacks at separate ticks avoid reacting to one transient
// layout pass. A failed shrink is not worth keeping; fallback is terminal.
struct TrimConfirmation {
    unsigned revision{};
    bool pending{};
    bool Confirm(unsigned current, bool trimmed, bool shrunk) noexcept {
        if (!trimmed || !shrunk) {
            pending = false;
            return false;
        }
        if (!pending || revision != current) {
            revision = current;
            pending = true;
            return false;
        }
        pending = false;
        return true;
    }
};
constexpr bool CanCache(size_t units) noexcept {
    return units <= maxText;
}
}  // namespace tv3refine
#endif
