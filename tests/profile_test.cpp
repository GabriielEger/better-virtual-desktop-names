#include "../src/FitEngine.hpp"
#include "../src/Profiles.hpp"
#include <cassert>
#include <iostream>
using namespace tv3fit;
int main(){
    Policy p; p.minimum=6;p.singlePercent=35;p.wrapPercent=40;
    auto adaptive=ProfilePolicy(Profile::Adaptive,p,false);
    assert(adaptive.singleShrink&&adaptive.wrap&&adaptive.wrapShrink);
    assert(adaptive.minimum==11&&adaptive.singlePercent==10&&adaptive.wrapPercent==15);
    auto fit=[&](double single,double multi,Policy q,double normal=12.){return Choose(normal,q,[&](double f,int,bool w){return f<=(w?multi:single)+1e-7;});};
    assert(fit(12,12,adaptive).stage==Stage::Normal);
    auto r=fit(11.5,12,adaptive);assert(r.stage==Stage::SingleShrink&&r.font==11.5);
    r=fit(10.9,12,adaptive);assert(r.stage==Stage::WrapNormal&&r.font==12);
    r=fit(10.9,11.5,adaptive);assert(r.stage==Stage::WrapShrink&&r.font==11.5);
    r=fit(8,8,adaptive);assert(r.overflow&&r.font==12);
    r=fit(8,8,adaptive,10);assert(r.overflow&&r.font==10);
    auto readability=ProfilePolicy(Profile::Readability,p,false);assert(!readability.singleShrink&&readability.wrap&&readability.wrapShrink&&readability.wrapPercent==10);
    assert(fit(11.5,12,readability).stage==Stage::WrapNormal);
    auto single=ProfilePolicy(Profile::SingleLine,p,false);assert(single.singleShrink&&!single.wrap&&!single.wrapShrink);assert(!fit(8,12,single).wrap);
    auto wrap=ProfilePolicy(Profile::WrapOriginal,p,false);assert(!wrap.singleShrink&&wrap.wrap&&!wrap.wrapShrink);assert(fit(11.5,12,wrap).stage==Stage::WrapNormal);assert(fit(8,8,wrap).font==12);
    auto width=ProfilePolicy(Profile::WidthOnly,p,false);assert(!width.singleShrink&&!width.wrap&&!width.wrapShrink);assert(fit(8,12,width).font==12);
    p.singleShrink=false;p.wrap=false;p.wrapShrink=true;
    auto custom=ProfilePolicy(Profile::Custom,p,false);assert(!custom.singleShrink&&!custom.wrap&&custom.wrapShrink&&custom.minimum==6&&custom.wrapPercent==40);
    auto override=ProfilePolicy(Profile::Adaptive,p,true);assert(override.singleShrink&&override.wrap&&override.wrapShrink&&override.minimum==6&&override.wrapPercent==40);
    unsigned checks=0;
    for(auto mode:{Profile::Adaptive,Profile::Readability,Profile::SingleLine,Profile::WrapOriginal,Profile::WidthOnly})for(double normal:{8.,10.,11.,12.,13.,16.,24.})for(int a=0;a<=240;++a){
        auto q=ProfilePolicy(mode,p,false);auto result=fit(a/10.,a/8.,q,normal);
        assert(result.font<=normal+1e-7&&result.font>=std::min(normal,11.)-1e-7);
        if(result.stage==Stage::WrapNormal)assert(result.font==normal);
        if(mode==Profile::WidthOnly||mode==Profile::WrapOriginal)assert(result.font==normal);
        ++checks;
    }
    std::cout<<"PASS: "<<checks<<" profile combinations + 17 targeted checks\n";
}
