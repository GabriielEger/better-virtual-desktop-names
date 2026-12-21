// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <memory>
#include <stdexcept>

namespace tv3events {
// Each delegate captures its own shared witness. The ledger holds weak
// witnesses only. Even when an API reports successful revocation, a delegate
// still retained by its source is observable and prevents local release.
// This is a necessary condition, NOT proof of global/native quiescence.
template<unsigned Count>
class CallbackWitness {
    struct Lifetime {};
    std::array<std::weak_ptr<Lifetime>, Count> refs_{};
public:
    auto New(unsigned slot) {
        if (slot >= Count || !refs_[slot].expired())
            throw std::logic_error("delegate slot still alive or invalid");
        auto life = std::make_shared<Lifetime>();
        refs_[slot] = life;
        return life;
    }
    unsigned Live() const noexcept {
        unsigned n = 0;
        for (const auto& ref : refs_) n += !ref.expired();
        return n;
    }
};
} // namespace tv3events
