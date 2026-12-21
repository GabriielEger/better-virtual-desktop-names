// SPDX-License-Identifier: GPL-3.0-only
#ifndef TV3_EVENT_RUNTIME_POLICY_HPP
#define TV3_EVENT_RUNTIME_POLICY_HPP
#include <cstdint>
namespace tv3eventpolicy {
// A posted message that was dispatched is no longer outstanding, even
// if a nested loop made the handler unable to perform the requested work.
constexpr bool ConsumeWake(bool update, bool blocked, bool& posted, bool& rerun) noexcept {
    if (update) posted = false;
    if (blocked) rerun = true;
    return !blocked;
}
// A proved non-Auto native cell can be fitted on its first valid sample.
// Ambiguous Auto geometry requires a second matching sample, separated by
// one scheduling interval rather than a blanket delay for every control.
constexpr bool FirstGeometryReady(bool explicitSafe, bool sameSample,
                                  std::uint64_t elapsed) noexcept {
    return explicitSafe || (sameSample && elapsed >= 16);
}
// Fast bounded initial discovery. Six attempts, no permanent polling.
constexpr unsigned maxRootAttempts = 6;
constexpr std::uint64_t RootRetry(unsigned attempts) noexcept {
    return attempts == 5 ? 512 :
           attempts >= 1 && attempts < 5 ? (16ull << (attempts - 1)) : 0;
}
// Broaden only a finite in-session search on the actual XAML owner; never
// use an unbounded scan of other Explorer roots.
constexpr unsigned CrossThreadNodes(unsigned attempt) noexcept {
    return attempt <= 1 ? 128 : attempt <= 3 ? 256 : 512;
}
constexpr bool RetryMaterialization(unsigned targets, bool session, unsigned attempts) noexcept {
    return !targets && session && attempts < 5;
}
// Only explicit target events may request an inline pass. Editor text work
// that changes font metrics stays deferred to preserve the IME ordering.
constexpr bool EarlyTargetAllowed(bool loadedEvent, bool sizeEvent, bool textEvent,
                                  bool editor, bool editorShrink, bool haveGeometry) noexcept {
    return loadedEvent || (sizeEvent && !haveGeometry) ||
           (textEvent && (!editor || !editorShrink));
}
// A container event may precede application of the native item template.
// Reopen the existing layout fallback only during this short materialization window.
constexpr std::uint64_t ContainerMaterializationUntil(std::uint64_t now) noexcept { return now + 250; }
constexpr bool AllowRootLayout(bool listActive, std::uint64_t now, std::uint64_t materializeUntil) noexcept {
    return !listActive || now < materializeUntil;
}
// Keep an independently scheduled list subscription alive through early walks
// and the cooldown. Only a deferred owner pass may attempt the binding.
enum class ListProbeAction { Cancel, Wait, Bind };
constexpr ListProbeAction PlanListProbe(bool eligible, bool inlinePass,
                                       std::uint64_t now, std::uint64_t due) noexcept {
    if (!eligible) return ListProbeAction::Cancel;
    return inlinePass || now < due ? ListProbeAction::Wait : ListProbeAction::Bind;
}
// A synchronous return through a private window is the normal unload barrier.
// An exited owner with no callback witnesses can be abandoned without releasing
// apartment-bound records. Never treat a live delegate as safe to unmap.
enum class EndpointEnd { Active, Closing, Detached, Lost };
enum class CleanupAction { Done, Send, Recover, DisposeEmptyDead, AbandonDead, Wait };
constexpr CleanupAction OwnerCleanup(bool cleaned, bool dead, bool alive,
                                      EndpointEnd end, bool empty, bool endpointOwned,
                                      bool recoveryOwned, unsigned witnesses) noexcept {
    if (dead) {
        if (witnesses) return CleanupAction::Wait;
        return empty ? CleanupAction::DisposeEmptyDead : CleanupAction::AbandonDead;
    }
    if (cleaned && end == EndpointEnd::Active && !endpointOwned && !recoveryOwned)
        return CleanupAction::Done;
    if (!alive || end == EndpointEnd::Closing) return CleanupAction::Wait;
    return endpointOwned || recoveryOwned ? CleanupAction::Send : CleanupAction::Recover;
}
} // namespace tv3eventpolicy
#endif
