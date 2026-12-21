#include "ScrollPolicy.hpp"
#include <cassert>
#include <limits>
int main() {
    using desktop_scroll::NextOffset;
    assert(NextOffset(200,1000,400,120)==40);
    assert(NextOffset(200,1000,400,-120)==360);
    assert(NextOffset(200,1000,400,60)==120);
    assert(NextOffset(200,1000,400,1200)==0);
    assert(NextOffset(200,1000,400,-1200)==600);
    assert(NextOffset(0,100,400,-120)==0);
    assert(NextOffset(20,100,50,0)==20);
    assert(NextOffset(20,100,50,std::numeric_limits<double>::infinity())==20);
}
