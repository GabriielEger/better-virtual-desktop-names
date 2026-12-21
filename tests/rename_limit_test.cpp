#include "../src/RenameLimitPolicy.hpp"
#include <cassert>
#include <iostream>
int main(){
 using tv3rename::Extend;
 unsigned long long count=0;
 for(int native=0;native<=4097;++native)for(int requested=-1;requested<=4097;++requested){
   auto v=Extend(native,requested);
   assert(v==native || (native>0 && (v==0 || v>native)));
   if(native==0 || requested<0 || requested>4096)assert(v==native);
   else if(requested==0)assert(v==0);
   else assert(v==(requested>native?requested:native));
   ++count;
 }
 std::cout<<count<<" rename policy cases passed\n";
}
