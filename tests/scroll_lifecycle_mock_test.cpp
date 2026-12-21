// SPDX-License-Identifier: GPL-3.0-only
// Portable lifecycle, witness, settings-race and failure-injection mocks
// covering SCROLL-P08, SCROLL-P09, SCROLL-P10 and SCROLL-P11.
#include "../experimental/CallbackWitness.hpp"
#include "../src/EventRuntimePolicy.hpp"
#include "../src/HardeningPolicy.hpp"
#include "../src/ScrollPolicy.hpp"
#include <atomic>
#include <cassert>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <vector>

using tv3events::CallbackWitness;
using tv3scroll::BurstState;
using tv3scroll::EvaluateRoute;
using tv3scroll::RouteContext;
using tv3scroll::RouteReject;
using tv3scroll::ShouldMarkHandled;

struct MockSurface {
    int xamlRootId = 1;
    bool loaded = true;
    bool failAttach = false;
    bool failRemove = false;
    bool retainDelegateAfterRemove = false;
    std::shared_ptr<void> activeDelegate;
    std::shared_ptr<void> leakedDelegate;
    int attachCount = 0;
    int removeCount = 0;
};

struct MockScrollWatch {
    int ownerTid = 1;
    std::weak_ptr<MockSurface> surface;
    CallbackWitness<1> witness;
    std::optional<int> token;
    bool stopped = false;
    bool attached = false;
    BurstState burst{};

    bool Attach(int currentTid, std::shared_ptr<MockSurface> const& surf) {
        if (currentTid != ownerTid || token || witness.Live() || !surf)
            return false;
        surface = surf;
        if (surf->failAttach) return false;
        auto w = witness.New(0);
        surf->activeDelegate = w;
        ++surf->attachCount;
        token = surf->attachCount;
        attached = true;
        return true;
    }

    bool Detach(int currentTid) {
        if (currentTid != ownerTid) return false;
        stopped = true;
        tv3scroll::ResetBurst(burst);
        auto surf = surface.lock();
        if (!surf) {
            if (witness.Live()) return false;
            token.reset();
            attached = false;
            return true;
        }
        if (token) {
            if (surf->failRemove) {
                attached = false;
                return false;
            }
            ++surf->removeCount;
            if (surf->retainDelegateAfterRemove)
                surf->leakedDelegate = surf->activeDelegate;
            surf->activeDelegate.reset();
            token.reset();
        }
        attached = false;
        return !token && !witness.Live();
    }
};

struct MockPendingRoot {
    std::weak_ptr<MockSurface> root;
    std::unique_ptr<MockScrollWatch> scrollWatch;
    unsigned scrollAttempts = 0;
    bool DetachScroll(int tid) {
        if (!scrollWatch) return true;
        if (!scrollWatch->Detach(tid)) return false;
        scrollWatch.reset();
        return true;
    }
};

struct MockOwner {
    int tid = 1;
    bool dead = false;
    bool restored = true;
    bool abandoned = false;
    unsigned generation = 1;
    bool cfgScrollAnywhere = false;
    bool imeComposing = false;
    std::map<int, MockPendingRoot> pendingRoots;
    std::map<int, int> entries;

    bool Dead() const noexcept { return dead; }
    unsigned DeadWitnesses() const noexcept {
        unsigned live = 0;
        for (auto const& kv : pendingRoots)
            if (kv.second.scrollWatch) live += kv.second.scrollWatch->witness.Live();
        return live;
    }
};

static bool HasBindingForXamlRoot(MockOwner const& owner, int excludeKey, int xrId) {
    for (auto const& kv : owner.pendingRoots) {
        if (kv.first == excludeKey || !kv.second.scrollWatch || !kv.second.scrollWatch->attached)
            continue;
        if (auto s = kv.second.scrollWatch->surface.lock(); s && s->xamlRootId == xrId)
            return true;
    }
    return false;
}

static void Reconcile(MockOwner& owner,
                      std::atomic<bool> const& scrollEnabled,
                      std::atomic<unsigned> const& globalGen) {
    if (!scrollEnabled.load()) {
        for (auto& kv : owner.pendingRoots) {
            kv.second.scrollAttempts = 0;
            kv.second.DetachScroll(owner.tid);
        }
        return;
    }
    if (owner.generation != globalGen.load() || !owner.cfgScrollAnywhere) return;
    for (auto& kv : owner.pendingRoots) {
        auto& pr = kv.second;
        auto surf = pr.root.lock();
        if (!surf || !surf->loaded) {
            pr.DetachScroll(owner.tid);
            if (surf) pr.scrollAttempts = 0;
            continue;
        }
        if (pr.scrollWatch && pr.scrollWatch->attached) continue;
        if (pr.scrollWatch && !pr.DetachScroll(owner.tid)) continue;
        if (!tv3scroll::AllowScrollDiscovery(true, true, true, false, pr.scrollAttempts))
            continue;
        if (HasBindingForXamlRoot(owner, kv.first, surf->xamlRootId)) continue;
        ++pr.scrollAttempts;
        auto w = std::make_unique<MockScrollWatch>();
        w->ownerTid = owner.tid;
        if (w->Attach(owner.tid, surf)) {
            pr.scrollWatch = std::move(w);
        }
    }
}

int main() {
    // SCROLL-P08: transactional attach, duplicate prevention, removal failure,
    // source expired with/without live witness, wrong-thread rejection
    {
        auto surf = std::make_shared<MockSurface>();
        MockScrollWatch w;
        w.ownerTid = 10;
        assert(!w.Attach(99, surf)); // wrong thread
        assert(w.Attach(10, surf));
        assert(w.witness.Live() == 1);
        assert(!w.Attach(10, surf)); // duplicate attach refused
        assert(surf->attachCount == 1);

        // Removal failure retains token & witness
        surf->failRemove = true;
        assert(!w.Detach(10));
        assert(w.token.has_value() && w.witness.Live() == 1);
        surf->failRemove = false;

        // Wrong thread detach refused
        assert(!w.Detach(99));

        // Successful detach clears token and expires witness
        assert(w.Detach(10));
        assert(!w.token.has_value() && w.witness.Live() == 0);
        // Repeated detach is idempotent
        assert(w.Detach(10));

        // Source expired WITH live external delegate -> Detach must return false
        auto surf2 = std::make_shared<MockSurface>();
        MockScrollWatch w2;
        w2.ownerTid = 10;
        assert(w2.Attach(10, surf2));
        auto externalHold = surf2->activeDelegate;
        surf2.reset(); // surface destroyed, delegate still held externally
        assert(!w2.Detach(10));
        assert(w2.witness.Live() == 1);
        // Once external delegate is released, detach succeeds
        externalHold.reset();
        assert(w2.Detach(10));
        assert(w2.witness.Live() == 0);
    }

    // SCROLL-P09: settings OFF->ON->OFF before owner pass, OFF during IME deferral,
    // stale generation rejection, enable while open, disable while closed
    {
        std::atomic<bool> scrollEnabled{false};
        std::atomic<unsigned> globalGen{1};
        MockOwner owner;
        owner.tid = 1;
        auto surf = std::make_shared<MockSurface>();
        owner.pendingRoots[1].root = surf;

        // OFF -> ON -> OFF before owner pass: zero attaches
        scrollEnabled.store(true);
        ++globalGen;
        scrollEnabled.store(false);
        ++globalGen;
        Reconcile(owner, scrollEnabled, globalGen);
        assert(surf->attachCount == 0 && !owner.pendingRoots[1].scrollWatch);

        // Enable while open
        scrollEnabled.store(true);
        ++globalGen;
        // Stale generation blocks routing AND discovery until owner applies config
        RouteContext staleCtx{};
        staleCtx.featureEnabled = true;
        staleCtx.modReady = true;
        staleCtx.generationCurrent = (owner.generation == globalGen.load());
        assert(EvaluateRoute(staleCtx).reject == RouteReject::StaleGeneration);
        Reconcile(owner, scrollEnabled, globalGen);
        assert(!owner.pendingRoots[1].scrollWatch);

        // Owner applies config -> binds immediately
        owner.cfgScrollAnywhere = true;
        owner.generation = globalGen.load();
        Reconcile(owner, scrollEnabled, globalGen);
        assert(owner.pendingRoots[1].scrollWatch && surf->attachCount == 1);

        // Now IME composition is active (fitting config update deferred), user turns scroll OFF:
        // delivery fence is immediate AND Reconcile detaches without waiting for IME!
        owner.imeComposing = true;
        scrollEnabled.store(false);
        ++globalGen;
        // Immediate delivery fence even before owner pass:
        RouteContext fencedCtx{};
        fencedCtx.featureEnabled = scrollEnabled.load();
        assert(EvaluateRoute(fencedCtx).reject == RouteReject::Disabled);
        // Owner pass runs ReconcileScroll even though owner.generation != globalGen (IME deferred)
        Reconcile(owner, scrollEnabled, globalGen);
        assert(!owner.pendingRoots[1].scrollWatch && surf->removeCount == 1);
    }

    // SCROLL-P10: canonical XamlRoot deduplication, reload/unload, dead owner
    // witness accounting and empty-owner reaping guard
    {
        std::atomic<bool> scrollEnabled{true};
        std::atomic<unsigned> globalGen{1};
        MockOwner owner;
        owner.tid = 7;
        owner.generation = 1;
        owner.cfgScrollAnywhere = true;

        auto s1 = std::make_shared<MockSurface>();
        s1->xamlRootId = 42;
        auto s2 = std::make_shared<MockSurface>();
        s2->xamlRootId = 42; // duplicate wrapper for same XamlRoot
        owner.pendingRoots[1].root = s1;
        owner.pendingRoots[2].root = s2;

        Reconcile(owner, scrollEnabled, globalGen);
        // Exactly one subscription for XamlRoot 42
        assert((owner.pendingRoots[1].scrollWatch != nullptr) !=
               (owner.pendingRoots[2].scrollWatch != nullptr));
        assert(s1->attachCount + s2->attachCount == 1);

        // Unload detaches scrollWatch; reload rebinds once
        s1->loaded = false;
        s2->loaded = false;
        Reconcile(owner, scrollEnabled, globalGen);
        assert(!owner.pendingRoots[1].scrollWatch && !owner.pendingRoots[2].scrollWatch);
        s1->loaded = true;
        Reconcile(owner, scrollEnabled, globalGen);
        assert(owner.pendingRoots[1].scrollWatch && s1->attachCount == 2);

        // Dead owner with live scroll witness is NOT reapable as empty and yields Wait
        owner.dead = true;
        assert(!tv3hardening::ReapableEmptyDeadOwner(owner));
        assert(owner.DeadWitnesses() == 1);
        auto act = tv3eventpolicy::OwnerCleanup(
            false, true, false, tv3eventpolicy::EndpointEnd::Active,
            owner.entries.empty() && owner.pendingRoots.empty(),
            false, false, owner.DeadWitnesses());
        assert(act == tv3eventpolicy::CleanupAction::Wait);

        // After proper detach and clearing pendingRoots, empty dead owner IS reapable
        owner.dead = false;
        assert(owner.pendingRoots[1].DetachScroll(owner.tid));
        owner.pendingRoots.clear();
        owner.dead = true;
        assert(owner.DeadWitnesses() == 0);
        assert(tv3hardening::ReapableEmptyDeadOwner(owner));
    }

    // SCROLL-P11: failure injection — attach failure leaves no orphan witness;
    // ChangeView rejection / exception never marks Handled
    {
        auto failingSurf = std::make_shared<MockSurface>();
        failingSurf->failAttach = true;
        MockScrollWatch w;
        w.ownerTid = 5;
        assert(!w.Attach(5, failingSurf));
        assert(w.witness.Live() == 0 && !w.token.has_value());
        assert(!ShouldMarkHandled(false, false));
        assert(!ShouldMarkHandled(true, false));
    }

    std::cout << "PASS SCROLL-P08..P11: transactional attach/detach, IME/generation toggle race, XamlRoot dedup, dead-owner witness accounting, failure injection\n";
}
