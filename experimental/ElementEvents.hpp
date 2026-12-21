// SPDX-License-Identifier: GPL-3.0-only
// Owner-thread event token ledger.
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <utility>

namespace tv3events {
// The backend must use a live owner-thread identity (not a recycled TID alone)
// and keep the event source alive until every subscription is revoked. A failed
// Register must mean no registration occurred; if native success is ambiguous,
// the backend must fail closed before the adapter can be enabled.
enum class Event : unsigned { Loaded, SizeChanged, Text, Unloaded, Count };
enum class Phase { Idle, Attaching, Active, Detaching, Detached };
enum class Result { Complete, WrongThread, Stopping, Busy, Failed, Outstanding };
using Owner = std::uint64_t;
using Token = std::int64_t;

// All operations except RequestStop are serialized on the verified owner
// thread. Do not expose the object's lifetime to foreign-thread callers.
// Backend: Token Register(Event); bool Revoke(Event, Token); exceptions allowed.
// A false/throwing Revoke retains the token. No inference from weak failure.
class ElementEvents {
    static constexpr auto count = static_cast<unsigned>(Event::Count);
    const Owner owner_;
    std::array<std::optional<Token>, count> tokens_{};
    std::atomic<bool> stop_{false};
    Phase phase_ = Phase::Idle;
    unsigned active_ = 0;

    template<class Backend>
    Result RevokeAll(Backend& backend) noexcept {
        phase_ = Phase::Detaching;
        revoking_ = true;
        for (unsigned i = count; i > 0; --i) {
            auto& token = tokens_[i - 1];
            if (!token) continue;
            try {
                if (backend.Revoke(static_cast<Event>(i - 1), *token))
                    token.reset();
            } catch (...) { /* keep token for retry */ }
        }
        revoking_ = false;
        if (Outstanding()) return Result::Outstanding;
        phase_ = Phase::Detached;
        return Result::Complete;
    }
public:
    explicit ElementEvents(Owner owner) noexcept : owner_(owner) {}
    ElementEvents(const ElementEvents&) = delete;
    ElementEvents& operator=(const ElementEvents&) = delete;
    // The owner must enforce CanRelease before destruction.
    void RequestStop() noexcept { stop_.store(true); }
    unsigned Outstanding() const noexcept {
        unsigned n = 0;
        for (auto const& token : tokens_) n += token.has_value();
        return n;
    }
    bool CanRelease(Owner current) const noexcept {
        return owner_ && current == owner_ && active_ == 0 && Outstanding() == 0 &&
               (phase_ == Phase::Idle || phase_ == Phase::Detached);
    }
    template<class Backend>
    Result Attach(Owner current, Backend& backend) noexcept {
        if (!owner_ || current != owner_) return Result::WrongThread;
        if (stop_.load()) return Result::Stopping;
        if (phase_ != Phase::Idle || active_) return Result::Busy;
        phase_ = Phase::Attaching;
        for (unsigned i = 0; i < count; ++i) {
            if (stop_.load()) {
                auto r = RevokeAll(backend);
                return r == Result::Complete ? Result::Stopping : r;
            }
            try {
                tokens_[i] = backend.Register(static_cast<Event>(i));
            } catch (...) {
                auto r = RevokeAll(backend);
                return r == Result::Complete ? Result::Failed : r;
            }
        }
        if (stop_.load()) {
            auto r = RevokeAll(backend);
            return r == Result::Complete ? Result::Stopping : r;
        }
        phase_ = Phase::Active;
        return Result::Complete;
    }
    // Callback invokes only invalidation; not arbitrary XAML property writes.
    // No mutation during registration/revocation or nested callback execution.
    // A stop arriving after entry requires the caller's owner-thread drain.
    template<class Invalidate>
    bool Dispatch(Owner current, Invalidate&& invalidate) noexcept {
        if (current != owner_ || phase_ != Phase::Active || stop_.load() || active_)
            return false;
        ++active_;
        struct Exit { unsigned& n; ~Exit() { --n; } } exit{active_};
        try { std::forward<Invalidate>(invalidate)(); return true; }
        catch (...) { return false; }
    }
    template<class Backend>
    Result Detach(Owner current, Backend& backend) noexcept {
        if (!owner_ || current != owner_) return Result::WrongThread;
        RequestStop();
        // Includes reentrant detach from inside Register/Revoke or callback.
        if (active_ || phase_ == Phase::Attaching || revoking_) return Result::Busy;
        return RevokeAll(backend);
    }
private:
    bool revoking_ = false;
};
} // namespace tv3events
