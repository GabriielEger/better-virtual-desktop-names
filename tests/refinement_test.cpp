#include "../src/FitEngine.hpp"
#include "../src/Profiles.hpp"
#include "../src/RefinementPolicy.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <string>
using namespace tv3refine;
int main() {
    assert(Decimal(L" 12,5\t", 10, 0, 40)==12.5);
    assert(Decimal(L".25", 1, .25, 2)==.25);
    assert(Decimal(L"0", 11, 0, 32)==0);
    assert(Decimal(L"1000", 10, 0, 40)==40);
    assert(Decimal(L"0.1", 1, .25, 2)==.25);
    for (auto v : {L"",L" ",L".",L"-1",L"+1",L"nan",L"1.2,3",L"2 e3",L"3 4",L"1e9"}) assert(Decimal(v, 10,0,40)==10);
    assert(Decimal(nullptr,10,0,40)==10);
    auto longValue=std::wstring(130,L'9');assert(Decimal(longValue.c_str(),10,0,40)==10);
    int a,b,c,d;
    Environment native{&a,&b,&c,1920,1080,1.};assert(native.Valid());
    Environment changed=native;changed.width=2560;
    EnvironmentChange watch;
    assert(!watch.Confirm(native,native,100));
    assert(!watch.Confirm(native,changed,101));
    assert(!watch.Confirm(native,changed,200));
    assert(watch.Confirm(native,changed,201));
    changed.card=&d;assert(!watch.Confirm(native,changed,202));
    assert(watch.Confirm(native,changed,302));
    assert(!watch.Confirm(native,native,303)&&!watch.pending);
    changed.width=std::numeric_limits<double>::quiet_NaN();assert(!watch.Confirm(native,changed,400));
    changed=native;changed.dpi=1.25;assert(!watch.Confirm(native,changed,500));assert(watch.Confirm(native,changed,600));
    // Churning unrelated roots cannot reset per-epoch limits.
    RootBudget budget;
    for(unsigned i=0;i<4;++i) assert(budget.Admit(1,false));
    assert(!budget.Admit(1,false));
    for(unsigned i=0;i<6;++i) assert(budget.Search(1,false));
    assert(!budget.Search(1,false));
    for(unsigned i=4;i<8;++i) assert(budget.Admit(1,true));
    assert(!budget.Admit(1,true));
    for(unsigned i=6;i<12;++i) assert(budget.Search(1,true));
    assert(!budget.Search(1,true));
    assert(budget.Admit(2,false)&&budget.Search(2,false));
    TextObservation<std::wstring> observation;
    assert(observation.Changed(L"first",false));
    assert(!observation.Changed(L"first",false));
    assert(observation.Changed(L"other",false)); // same length, different text
    assert(!observation.Changed(L"other",true));
    assert(observation.Changed(L"other",false));
    std::wstring oversizedName(maxText+1,L'a');
    assert(observation.Changed(oversizedName,false)&&!observation.last);
    oversizedName[0]=L'b';assert(!observation.Changed(oversizedName,false));
    oversizedName+=L'c';assert(observation.Changed(oversizedName,false)&&!observation.last);
    observation.Reset();assert(observation.Changed(oversizedName,false));
    for(int cap=0;cap<=4096;++cap) for(size_t size:{size_t(0),size_t(1),size_t(256),size_t(4096),size_t(4097)}) {
        assert(SafeRestoreLimit(cap,size,false));assert(SafeRestoreLimit(cap,size,true)==(cap==0||size<=static_cast<size_t>(cap)));
    }
    assert(VerifyCurrent(1,1,true));assert(!VerifyCurrent(1,2,true));assert(!VerifyCurrent(1,1,false));
    TrimConfirmation trim;
    assert(!trim.Confirm(1,true,true));
    assert(!trim.Confirm(2,true,true));
    assert(trim.Confirm(2,true,true));
    assert(!trim.Confirm(2,true,true));
    assert(!trim.Confirm(2,false,true));
    assert(!trim.Confirm(2,true,false));
    assert(!trim.Confirm(2,true,true));
    assert(trim.Confirm(2,true,true));
    assert(CanCache(4096)&&!CanCache(4097));
    tv3fit::Policy policy;policy.singleShrink=false;policy.wrap=false;policy.wrapShrink=true;
    auto fit=tv3fit::Choose(12.,policy,[](double,int,bool wrap){return wrap;});
    assert(fit.stage==tv3fit::Stage::WrapNormal && fit.font==12 && fit.wrap);
    fit=tv3fit::Choose(12.,policy,[](double font,int,bool wrap){return wrap&&font<=11.5;});
    assert(fit.stage==tv3fit::Stage::WrapShrink && fit.font==11.5);
    std::cout<<"PASS refinement: parsing, scoped root budgets, environment stability, retry, verification, 40,970 cap-restore checks and stage classification\n";
}
