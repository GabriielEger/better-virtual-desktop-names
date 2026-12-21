// SPDX-License-Identifier: GPL-3.0-only
#ifndef TV3_HARDENING_POLICY_HPP
#define TV3_HARDENING_POLICY_HPP
#include <atomic>
namespace tv3hardening {
enum class BootstrapAction { Wait, RejectProcess, Resolve, Stop };
constexpr BootstrapAction DecideBootstrap(bool stopping,
                                          unsigned shellPid,
                                          unsigned ownPid,
                                          bool xaml,
                                          bool host) noexcept {
    if (stopping)
        return BootstrapAction::Stop;
    if (!shellPid)
        return BootstrapAction::Wait;
    if (shellPid != ownPid)
        return BootstrapAction::RejectProcess;
    return xaml && host ? BootstrapAction::Resolve : BootstrapAction::Wait;
}
// Capped exponential backoff for the cancellable bootstrap worker only.
constexpr unsigned NextBootstrapDelay(unsigned current) noexcept {
    return current >= 500 ? 1000 : current * 2;
}
constexpr bool CanActivate(unsigned discovery, unsigned host) noexcept {
    return discovery != 0 && host != 0;
}
enum class RestoreAction { Restore, Relinquish, Retry };
constexpr RestoreAction DecideRestore(bool contested,
                                      bool hasMatcher,
                                      bool bound,
                                      bool matches,
                                      bool readable) noexcept {
    if (contested || !hasMatcher || bound)
        return RestoreAction::Relinquish;
    if (!readable)
        return RestoreAction::Retry;
    return matches ? RestoreAction::Restore : RestoreAction::Relinquish;
}
// Inspect owner-local ledgers only after the real thread handle is signaled.
// Empty ledgers contain no apartment-bound objects or delegate witnesses;
// preserve a previous restoration failure even if the records are now empty.
template<class State>
bool ReapableEmptyDeadOwner(State const& state) noexcept {
    return state.Dead() && state.entries.empty() && state.pendingRoots.empty() &&
           state.restored && !state.abandoned;
}
// Close and acquire are a single atomic transaction. No work can enter after
// Close, and state cannot be destroyed while a previously acquired lease lives.
class WorkGate {
    static constexpr unsigned Closed = 1u << 31;
    std::atomic<unsigned> state{0};

   public:
    bool Enter() noexcept {
        auto current = state.load();
        while (!(current & Closed) && current < Closed - 1) {
            if (state.compare_exchange_weak(current, current + 1))
                return true;
        }
        return false;
    }
    void Leave() noexcept { state.fetch_sub(1); }
    void Close() noexcept { state.fetch_or(Closed); }
    bool Idle() const noexcept { return (state.load() & ~Closed) == 0; }
};
}  // namespace tv3hardening
#endif
