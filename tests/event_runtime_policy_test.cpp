#include "../src/EventRuntimePolicy.hpp"
#include <cassert>
#include <iostream>
using namespace tv3eventpolicy;
int main() {
    // Regression: an unrelated nested pump consumes the only update while
    // a root hook/early callback holds its guard. A new request can post.
    bool posted = true, rerun = false;
    assert(!ConsumeWake(true, true, posted, rerun));
    assert(!posted && rerun);
    posted = true; rerun = false;
    assert(!ConsumeWake(false, true, posted, rerun));
    assert(posted && rerun); // timer/show is not the queued update
    assert(ConsumeWake(true, false, posted, rerun));
    assert(!posted);
    assert(FirstGeometryReady(true, false, 0));
    assert(!FirstGeometryReady(false, false, 1000));
    assert(!FirstGeometryReady(false, true, 15));
    assert(FirstGeometryReady(false, true, 16));
    assert(maxRootAttempts==6);
    for (unsigned i=0;i<20;++i) {
        assert(CrossThreadNodes(i)<=512);
        assert(RetryMaterialization(0,true,i)==(i<5));
        assert(!RetryMaterialization(1,true,i));
        assert(!RetryMaterialization(0,false,i));
    }
    assert(CrossThreadNodes(1)==128 && CrossThreadNodes(2)==256 && CrossThreadNodes(4)==512);
    assert(RootRetry(0)==0 && RootRetry(1)==16 && RootRetry(2)==32 && RootRetry(3)==64 && RootRetry(4)==128 && RootRetry(5)==512 && RootRetry(6)==0);
    for (bool editor : {false,true}) for (bool shrink : {false,true}) for (bool have : {false,true}) {
        assert(EarlyTargetAllowed(true,false,false,editor,shrink,have));
        assert(EarlyTargetAllowed(false,true,false,editor,shrink,have)==!have);
        assert(EarlyTargetAllowed(false,false,true,editor,shrink,have)==(!editor||!shrink));
        assert(!EarlyTargetAllowed(false,false,false,editor,shrink,have));
    }
    using End=EndpointEnd; using A=CleanupAction;
    assert(OwnerCleanup(true,false,true,End::Active,false,false,false,0)==A::Done);
    assert(OwnerCleanup(false,false,true,End::Active,false,true,false,0)==A::Send);
    assert(OwnerCleanup(false,true,false,End::Active,true,false,false,0)==A::DisposeEmptyDead);
    assert(OwnerCleanup(false,true,false,End::Active,false,false,false,0)==A::AbandonDead);
    assert(OwnerCleanup(false,true,false,End::Active,false,false,false,1)==A::Wait);
    assert(OwnerCleanup(false,false,true,End::Detached,false,false,true,0)==A::Send);
    assert(OwnerCleanup(false,false,true,End::Lost,false,false,false,0)==A::Recover);
    assert(OwnerCleanup(false,false,true,End::Closing,false,false,true,0)==A::Wait);
    assert(OwnerCleanup(false,false,false,End::Active,false,false,false,0)==A::Wait);
    assert(OwnerCleanup(false,false,true,End::Active,false,false,false,0)==A::Recover);
    assert(AllowRootLayout(false,1000,0));
    assert(!AllowRootLayout(true,1000,0));
    assert(AllowRootLayout(true,1249,ContainerMaterializationUntil(1000)));
    assert(!AllowRootLayout(true,1250,ContainerMaterializationUntil(1000)));
    using List = ListProbeAction;
    // Early fitting during the cooldown must keep a deferred request alive;
    // no more layout input is necessary to reach the deadline.
    assert(PlanListProbe(true,true,1000,1250)==List::Wait);
    assert(PlanListProbe(true,false,1249,1250)==List::Wait);
    assert(PlanListProbe(true,true,1250,1250)==List::Wait);
    assert(PlanListProbe(true,false,1250,1250)==List::Bind);
    assert(PlanListProbe(true,false,1300,1250)==List::Bind);
    for (bool early : {false,true}) {
        assert(PlanListProbe(false,early,1000,1250)==List::Cancel);
        assert(PlanListProbe(false,early,1300,1250)==List::Cancel);
    }
    std::cout << "PASS event runtime timing/dead-owner policy (portable only)\n";
}
