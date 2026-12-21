// Synchronous cleanup joins a live owner through either private transport.
// Only a signaled thread handle permits foreign inspection of witness records.
static void CleanupOwners() noexcept {
    if (!registry) return;
    using Action = tv3eventpolicy::CleanupAction;
    constexpr ULONGLONG deadWitnessGraceMs = 1000;
    for (auto* s : registry->threads) {
        std::optional<ULONGLONG> deadWitnessSince;
        unsigned attempts = 0;
        for (;;) {
            auto hwnd = s->endpoint.load();
            auto backup = s->recovery.load();
            const bool dead = s->Dead();
            const bool alive = !dead && s->Alive();
            const bool cleaned = s->cleaned.load();
            const auto end = s->endpointEnd.load();
            const bool owned = alive && OwnsEndpoint(*s, hwnd);
            const bool recoveryOwned = alive && OwnsEndpoint(*s, backup);
            const bool empty = dead && s->entries.empty() && s->pendingRoots.empty();
            const unsigned witnesses = dead ? DeadOwnerWitnesses(*s) : 0;
            auto action = tv3eventpolicy::OwnerCleanup(s->cleanupJoined.load(), dead, alive, end, empty, owned, recoveryOwned, witnesses);
            if (action == Action::Done) break;
            // The signaled owner cannot execute revocation. Allow a short
            // grace period for a delayed external release, then abandon the
            // records rather than block Windhawk's engine indefinitely.
            // This is a bounded-risk fallback, NOT proof of delegate quiescence:
            // a later invocation or Release may still enter the unloaded DLL.
            bool deadWitnessTimeout = false;
            if (dead && witnesses && action == Action::Wait) {
                s->deliveryStopped.store(true);
                const auto now = GetTickCount64();
                if (!deadWitnessSince) deadWitnessSince = now;
                if (now - *deadWitnessSince < deadWitnessGraceMs) {
                    Sleep(50);
                    continue;
                }
                deadWitnessTimeout = true;
                action = Action::AbandonDead;
            }
            if (action == Action::DisposeEmptyDead || action == Action::AbandonDead) {
                s->deliveryStopped.store(true);
                // An empty, signaled owner has no remaining restoration
                // obligation. Retain a recorded restoration failure, and do
                // not extend this classification to a nonempty ledger.
                if (action == Action::AbandonDead && !cleaned)
                    s->restored = end == tv3eventpolicy::EndpointEnd::Detached && s->restored;
                s->cleaned.store(true);
                if (action == Action::DisposeEmptyDead && s->restored) {
                    Wh_Log(L"CLEANUP EMPTY_DEAD owner=%lu witnesses=0 abandoned=0 restored=1", s->tid);
                    break;
                }
                if (action == Action::AbandonDead) {
                    s->abandoned = true;
                    if (s->thread) { CloseHandle(s->thread); s->thread = nullptr; }
                }
                if (deadWitnessTimeout)
                    Wh_Log(L"CLEANUP DEAD_TIMEOUT owner=%lu witnesses=%u abandoned=1 restored=%d; delegate quiescence not proven",
                           s->tid, witnesses, s->restored);
                else
                    Wh_Log(L"CLEANUP DEAD owner=%lu witnesses=0 abandoned=%d restored=%d", s->tid, s->abandoned, s->restored);
                break;
            }
            if (dead) s->deliveryStopped.store(true);
            if (action == Action::Send) {
                if (!attempts) Wh_Log(L"CLEANUP begin owner=%lu", s->tid);
                // SendMessageW is synchronous; an acknowledged cleanup has
                // destroyed both windows and returned from its callback.
                if (SendMessageW(owned ? hwnd : backup, kCleanup, 0, 0) == 1 && s->cleaned.load()) {
                    s->cleanupJoined.store(true);
                    break;
                }
            } else if (action == Action::Recover) {
                if (RecoverEndpoint(*s)) { Wh_Log(L"CLEANUP recovery transport recreated owner=%lu", s->tid); continue; }
            }
            if (++attempts == 1 || attempts % 100 == 0)
                Wh_Log(L"CLEANUP BLOCKED owner=%lu alive=%d dead=%d witnesses=%u; safe unload not proven", s->tid, alive, dead, witnesses);
            Sleep(50);
        }
    }
}
