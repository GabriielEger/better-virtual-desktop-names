#include "../src/FitEngine.hpp"
#include <cassert>
#include <iostream>
#include <vector>
using namespace tv3fit;
static int checks=0;
void verify(bool b){++checks;if(!b){std::cerr<<"Failed check "<<checks<<"\n";std::abort();}}
int main(){
    Policy p;
    auto choose=[&](double singleThreshold,double wrapThreshold,Policy settings=Policy{}) {
        return Choose(12.,settings,[&](double font,int lines,bool wrap){return wrap&&lines>1?font<=wrapThreshold+1e-8:font<=singleThreshold+1e-8;});
    };
    auto r=choose(12,12);verify(r.stage==Stage::Normal&&r.font==12&&!r.wrap);
    r=choose(11.4,12);verify(r.stage==Stage::SingleShrink&&r.font==11.25&&!r.wrap);
    r=choose(10.5,12);verify(r.stage==Stage::SingleShrink&&r.font==10.5);
    r=choose(10.49,12);verify(r.stage==Stage::WrapNormal&&r.font==12&&r.wrap);
    r=choose(8,11.4);verify(r.stage==Stage::WrapShrink&&r.font==11.25&&r.wrap);
    r=choose(8,9.6);verify(r.stage==Stage::WrapShrink&&std::abs(r.font-9.6)<1e-6);
    r=choose(8,9.59);verify(r.stage==Stage::Overflow&&r.overflow&&r.font==12);
    p.singleShrink=false;r=choose(11,12,p);verify(r.stage==Stage::WrapNormal&&r.font==12);
    p.wrap=false;r=choose(11,11,p);verify(r.stage==Stage::WrapShrink&&r.font==11);
    p.wrapShrink=false;r=choose(11,12,p);verify(r.stage==Stage::Overflow&&r.font==12&&!r.wrap);
    p=Policy{};p.maxLines=1;r=choose(8,12,p);verify(r.stage==Stage::Overflow&&!r.wrap&&r.lines==1);
    p=Policy{};p.minimum=11;r=choose(10.5,12,p);verify(r.stage==Stage::WrapNormal&&r.font==12);
    p=Policy{};p.minimum=13;r=choose(11,12,p);verify(r.stage==Stage::WrapNormal&&r.font==12);
    p=Policy{};p.singlePercent=11.1;p.step=.5;r=choose(10.668,12,p);verify(r.stage==Stage::SingleShrink&&std::abs(r.font-10.668)<1e-6);
    p=Policy{};p.maxLines=3;r=Choose(12,p,[](double f,int n,bool w){return w&&n==3&&f==12;});verify(r.stage==Stage::WrapNormal&&r.lines==3);
    // Same string with narrower card; ensure increasing priority and reset to normal on wrap.
    std::vector<double> widths{280,260,230,160,100};
    std::vector<Stage> expect{Stage::Normal,Stage::SingleShrink,Stage::WrapNormal,Stage::WrapNormal,Stage::WrapShrink};
    for(size_t i=0;i<widths.size();++i) {
        r=Choose(12,Policy{},[&](double f,int n,bool w){return f*23<=widths[i]*(w?n:1);});
        // At 100, even minimum 9.6 requires 220.8 > 200: overflow.
        if(i==4) verify(r.stage==Stage::Overflow); else verify(r.stage==expect[i]);
    }
    for(int mask=0;mask<8;++mask) for(int lines=1;lines<=3;++lines) for(int threshold=0;threshold<=120;++threshold){
        p=Policy{};p.singleShrink=mask&1;p.wrap=mask&2;p.wrapShrink=mask&4;p.maxLines=lines;
        int calls=0;auto fit=[&](double f,int n,bool w){++calls;return f<=(threshold/10.+(w?n*1.25:0));};
        r=Choose(12,p,fit); verify(r.font<=12 && r.font>=9.6-1e-6 && r.lines<=lines && calls<100);
        if(r.overflow)verify(r.font==12);
        if(!r.overflow) verify(fit(r.font,r.lines,r.wrap));
        if(r.stage==Stage::WrapNormal) verify(r.font==12&&r.wrap);
    }
    std::cout<<"PASS: "<<checks<<" policy assertions\n";
}
