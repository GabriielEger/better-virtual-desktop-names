#include "../src/StablePolicy.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace tv3stable;
int main(){
    int tests=0;
    auto check=[&](bool v){++tests;if(!v){std::cerr<<"FAIL "<<tests<<'\n';std::abort();}};
    auto b=Slot(244,28,4,34,0,0,1,28);
    check(b&&b->width==206&&b->height==28);
    b=Slot(210,28,4,2,0,0,1,28);check(b&&b->width==204); // separate button column
    b=Slot(244,28,4,34,2,2,1,28);check(b&&b->height==24);
    check(!Slot(30,28,4,34,0,0,1,28));
    check(!Slot(244,0,4,34,0,0,1,28));
    check(!Slot(std::numeric_limits<double>::infinity(),28,4,34,0,0,1,28));
    check(!Slot(244,28,4,34,0,0,1.01,28));
    for(int w=100;w<=400;w+=5)for(int row=16;row<=40;row+=2)for(int reserve=16;reserve<=48;reserve+=4)for(double frac:{.25,.5,.75,1.}){
        b=Slot(w,row,4,reserve+2,1,1,frac,28);
        if(b){check(b->width+4+reserve+2<=w);check(b->height+2<=row);check(b->height<=28);}
    }
    check(ExtendSpan(0,1,4,1ULL<<3)==3);
    check(ExtendSpan(0,1,4,1ULL<<1)==1);
    check(ExtendSpan(1,1,5,1ULL<<4)==3);
    check(ExtendSpan(63,1,64,0)==1);
    check(ExtendSpan(0,1,0,0)==1);
    check(ExtendSpan(1,4,3,0)==4);
    for(int count=1;count<=8;++count)for(int start=0;start<count;++start)for(int span=1;span<=count-start;++span)for(unsigned mask=0;mask<(1U<<count);++mask){
        int out=ExtendSpan(start,span,count,mask);
        check(out>=span&&start+out<=count);
        for(int i=start+span;i<start+out;++i)check(!(mask&(1U<<i)));
        check(start+out==count||(mask&(1U<<(start+out))));
    }
    Request r;r.Start(100);check(r.Active(100));check(r.Active(1899));check(!r.Active(1900));
    r.Start(2000);r.Complete();for(unsigned long long t=2000;t<100000;t+=40)check(!r.Active(t));
    r.Start(100000);check(r.Active(100000));r.Complete();check(!r.Active(100001));
    std::cout<<"PASS: "<<tests<<" stability assertions\n";
}
