// Conditional property ownership. Never overwrite a binding or restore over
// an external writer. A property contested by another mod is left alone.
// Probe on the owning apartment, not during cross-thread disposal. An
// agile interface can be released from another apartment without using its
// UI methods. Unknown or non-agile references are never released off-thread.
static bool AgileAbi(void* abi) noexcept {
    if (!abi)
        return true;
    ::IAgileObject* agile = nullptr;
    auto hr = static_cast<::IUnknown*>(abi)->QueryInterface(
        __uuidof(::IAgileObject), reinterpret_cast<void**>(&agile));
    if (agile)
        agile->Release();
    return SUCCEEDED(hr);
}
// Property getters are called on the owner apartment; retained state contains
// typed scalar/enum/Thickness/HSTRING values, never XAML DependencyProperty or
// boxed COM references. This reduces apartment-bound retention during teardown.
using PropertyGetter = x::DependencyProperty (*)();
using Matcher = std::function<bool(f::IInspectable const&)>;
using Restorer = std::function<void(x::FrameworkElement const&,
                                    x::DependencyProperty const&)>;
struct Saved {
    PropertyGetter property{};
    Matcher matches;
    Restorer restore;
    bool contested = false;
};
template <class T>
bool Equal(T const& a, T const& b) {
    return a == b;
}
inline bool Equal(double a, double b) {
    return (std::isnan(a) && std::isnan(b)) || a == b ||
           (std::isfinite(a) && std::isfinite(b) && std::abs(a - b) < .001);
}
inline bool Equal(x::Thickness const& a, x::Thickness const& b) {
    return Equal(a.Left, b.Left) && Equal(a.Top, b.Top) &&
           Equal(a.Right, b.Right) && Equal(a.Bottom, b.Bottom);
}
template <class T>
bool BoxMatches(f::IInspectable const& value, T const& expected) noexcept {
    try {
        return value && Equal(winrt::unbox_value<T>(value), expected);
    } catch (...) {
        return false;
    }
}
struct Ownership {
    std::vector<Saved> saved;
    template <class T>
    bool Put(x::FrameworkElement const& e,
             PropertyGetter property,
             T const& value) {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T> ||
                          std::is_same_v<T, x::Thickness> ||
                          std::is_same_v<T, winrt::hstring>,
                      "Only value-type ownership is allowed");
        auto p = property();
        auto it = std::find_if(
            saved.begin(), saved.end(),
            [&](auto const& record) { return record.property == property; });
        const bool fresh = it == saved.end();
        if (e.GetBindingExpression(p)) {
            if (!fresh) {
                it->contested = true;
                return false;
            }
            return BoxMatches(e.GetValue(p), value);
        }
        auto current = e.ReadLocalValue(p);
        if (!fresh) {
            if (it->contested || !it->matches || !it->matches(current)) {
                it->contested = true;
                return false;
            }
            if (BoxMatches(current, value))
                return true;
        } else {
            if (BoxMatches(e.GetValue(p), value))
                return true;
            // Refuse unknown/bound local values. No boxed property is retained.
            Saved record;
            record.property = property;
            if (current == x::DependencyProperty::UnsetValue()) {
                record.matches = [](auto const& v) {
                    return v == x::DependencyProperty::UnsetValue();
                };
                record.restore = [](auto const& target, auto const& dp) {
                    target.ClearValue(dp);
                };
            } else if (!current) {
                if (property != &c::ToolTipService::ToolTipProperty)
                    return false;
                record.matches = [](auto const& v) { return !v; };
                record.restore = [](auto const& target, auto const& dp) {
                    target.SetValue(dp, f::IInspectable{nullptr});
                };
            } else {
                try {
                    T original = winrt::unbox_value<T>(current);
                    record.matches = [original](auto const& v) {
                        return BoxMatches(v, original);
                    };
                    record.restore = [original](auto const& target,
                                                auto const& dp) {
                        target.SetValue(dp, winrt::box_value(original));
                    };
                } catch (...) {
                    return false;
                }
            }
            saved.push_back(std::move(record));
            it = std::prev(saved.end());
        }
        // Prepare the new matcher and boxed value before writing. If the setter
        // throws after committing, keep the new matcher for conditional rollback.
        Matcher next = [value](auto const& v) { return BoxMatches(v, value); };
        auto boxed = winrt::box_value(value);
        auto previous = std::move(it->matches);
        it->matches = std::move(next);
        try {
            e.SetValue(p, boxed);
        } catch (...) {
            try {
                auto after = e.ReadLocalValue(p);
                if (!it->matches(after)) {
                    if (previous && previous(after)) {
                        if (fresh)
                            saved.erase(it);
                        else
                            it->matches = std::move(previous);
                    } else
                        it->contested = true;
                }
            } catch (
                ...) { /* retain attempted value for safe conditional restore */
            }
            throw;
        }
        return true;
    }
    bool StillOwns(x::FrameworkElement const& e) {
        for (auto& record : saved) {
            auto property = record.property();
            if (record.contested || !record.matches ||
                e.GetBindingExpression(property) ||
                !record.matches(e.ReadLocalValue(property))) {
                record.contested = true;
                return false;
            }
        }
        return true;
    }
    bool RestoreOne(x::FrameworkElement const& e,
                    PropertyGetter property) noexcept {
        auto it = std::find_if(saved.begin(), saved.end(), [&](auto const& r) {
            return r.property == property;
        });
        if (it == saved.end())
            return true;
        try {
            auto p = property();
            bool bound = static_cast<bool>(e.GetBindingExpression(p));
            bool matches = !it->contested && it->matches && !bound &&
                           it->matches(e.ReadLocalValue(p));
            auto action = tv3hardening::DecideRestore(
                it->contested, static_cast<bool>(it->matches), bound, matches,
                true);
            if (action == tv3hardening::RestoreAction::Restore)
                it->restore(e, p);
            saved.erase(it);
            return true;
        } catch (...) {
            Wh_Log(L"restore property failed; retained for retry");
            return false;
        }
    }
    bool Restore(x::FrameworkElement const& e) noexcept {
        bool complete = true;
        for (size_t i = saved.size(); i > 0; --i)
            if (!RestoreOne(e, saved[i - 1].property))
                complete = false;
        return complete;
    }
};
