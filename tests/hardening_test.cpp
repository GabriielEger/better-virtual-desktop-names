#include "../src/HardeningPolicy.hpp"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
int main() {
    using namespace tv3hardening;
    unsigned count=0;
    static_assert(NextBootstrapDelay(125)==250);
    static_assert(NextBootstrapDelay(250)==500);
    static_assert(NextBootstrapDelay(500)==1000);
    static_assert(NextBootstrapDelay(1000)==1000);
    for(unsigned stop=0;stop<2;++stop)
        for(unsigned pid=0;pid<3;++pid)
            for(unsigned xaml=0;xaml<2;++xaml)
                for(unsigned host=0;host<2;++host){
                    auto actual=DecideBootstrap(stop,pid,1,xaml,host);
                    auto expected=stop?BootstrapAction::Stop:!pid?BootstrapAction::Wait:
                        pid!=1?BootstrapAction::RejectProcess:xaml&&host?BootstrapAction::Resolve:BootstrapAction::Wait;
                    assert(actual==expected);++count;
                }
    for(unsigned x=0;x<12;++x)for(unsigned h=0;h<4;++h){assert(CanActivate(x,h)==(x>0&&h>0));++count;}
    for(unsigned bits=0;bits<32;++bits){
        bool contested=bits&1,matcher=bits&2,bound=bits&4,matches=bits&8,readable=bits&16;
        auto result=DecideRestore(contested,matcher,bound,matches,readable);
        if(contested||!matcher||bound)assert(result==RestoreAction::Relinquish);
        else if(!readable)assert(result==RestoreAction::Retry);
        else assert(result==(matches?RestoreAction::Restore:RestoreAction::Relinquish));
        ++count;
    }
    // Simulate owner ledger admission across a long session. A nonsignaled
    // owner must not even have its owner-local containers inspected.
    struct MockLedger {
        bool dead=false, restored=true, abandoned=false;
        struct Records {
            bool const* dead; bool present=false;
            bool empty() const noexcept { assert(*dead); return !present; }
        } entries{&dead}, pendingRoots{&dead};
        bool Dead() const noexcept { return dead; }
    };
    for(unsigned bits=0;bits<32;++bits) {
        MockLedger record; record.dead=bits&1; record.entries.present=bits&2;
        record.pendingRoots.present=bits&4; record.restored=bits&8; record.abandoned=bits&16;
        assert(ReapableEmptyDeadOwner(record)==(record.dead && !record.entries.present &&
               !record.pendingRoots.present && record.restored && !record.abandoned)); ++count;
    }
    // 100 sequential short-lived empty owners must not consume the 32-slot cap.
    std::vector<unsigned> owners;
    for(unsigned i=0;i<100;++i) {
        for(auto it=owners.begin();it!=owners.end();) {
            MockLedger old; old.dead=*it!=0; // persistent live owner 0
            if(ReapableEmptyDeadOwner(old)) it=owners.erase(it); else ++it;
        }
        assert(owners.size()<32); owners.push_back(i);
    }
    assert(owners.size()==2 && owners.front()==0);
    for(int round=0;round<100;++round){
        WorkGate gate;
        assert(gate.Enter());
        std::atomic<unsigned> admitted{0};
        std::vector<std::thread> workers;
        for(int i=0;i<4;++i)workers.emplace_back([&]{for(int j=0;j<200;++j){if(gate.Enter()){++admitted;gate.Leave();}}});
        gate.Close();assert(!gate.Enter());assert(!gate.Idle());gate.Leave();
        for(auto& w:workers)w.join();
        assert(gate.Idle());assert(!gate.Enter());
    }
    std::cout<<"PASS hardening policy: "<<count<<" policy cases + 100 concurrent gate runs\n";
}
