#include "../src/FitEngine.hpp"
#include "../src/Profiles.hpp"
#include "../src/StablePolicy.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace tv3fit;
int main(){
    auto p=ProfilePolicy(Profile::Adaptive,Policy{},false);
    struct Probe {double font; int lines; bool wrap;};
    std::vector<Probe> calls;
    auto run=[&](double singleMax,double wrapMax,double normal=12.){
        calls.clear();return Choose(normal,p,[&](double f,int n,bool w){calls.push_back({f,n,w});return f<=(w?wrapMax:singleMax)+1e-8;});};
    auto r=run(12,12);assert(r.stage==Stage::Normal&&r.font==12&&calls.size()==1);
    r=run(11.8,12);assert(r.stage==Stage::SingleShrink&&r.font==11.75&&calls.size()==2);
    r=run(10.99,12);assert(r.stage==Stage::WrapNormal&&r.font==12);
    assert(calls.back().wrap&&calls.back().font==12&&calls.back().lines==2);
    for(size_t i=0;i+1<calls.size();++i)assert(!calls[i].wrap);
    r=run(10.99,11.8);assert(r.stage==Stage::WrapShrink&&r.font==11.75);
    r=run(10.99,10.99);assert(r.overflow&&r.font==12&&r.wrap);
    r=run(9,9,10);assert(r.overflow&&r.font==10);
    assert(MeasuredFits(200,17,200,12,12,false)); // no height-driven single-line shrink
    assert(!MeasuredFits(200.2,10,200,20,20,false));
    assert(!MeasuredFits(190,30,200,28,28,true));
    assert(!MeasuredFits(190,28,200,30,27,true));
    assert(MeasuredFits(190,27.5,200,28,28,true));
    unsigned combinations=0;
    for(double native:{-2.,0.,4.,8.,12.,16.,20.})for(double custom:{0.,4.,8.,16.,24.})for(bool expand:{false,true})for(bool preserve:{false,true}){
        const double left=tv3stable::LeftMargin(native,custom,expand,preserve);
        assert(left==(expand&&!preserve?custom:native));
        auto budget=tv3stable::Slot(244,28,std::max(0.,left),34,0,0,1,28);
        assert(budget&&budget->width+std::max(0.,left)+34<=244);
        ++combinations;
    }
    for(int i=0;i<=240;++i)for(int j=0;j<=240;++j){
        double sw=i*.05,mw=j*.05;
        r=run(sw,mw);assert(r.font>=11&&r.font<=12);
        if(sw>=12)assert(r.stage==Stage::Normal&&r.font==12);
        else if(sw>=11)assert(r.stage==Stage::SingleShrink&&!r.wrap&&r.font<=sw+1e-8);
        else if(mw>=12)assert(r.stage==Stage::WrapNormal&&r.font==12);
        else if(mw>=11)assert(r.stage==Stage::WrapShrink&&r.wrap&&r.font<=mw+1e-8);
        else assert(r.overflow&&r.font==12);
        ++combinations;
    }
    std::cout<<"PASS: "<<combinations<<" priority/margin combinations and targeted measurement checks\n";
}
