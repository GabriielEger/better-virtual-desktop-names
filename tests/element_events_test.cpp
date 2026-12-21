// SPDX-License-Identifier: GPL-3.0-only
#include "../experimental/ElementEvents.hpp"
#include <array>
#include <cassert>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace tv3events;
struct Backend {
    std::array<bool, 4> live{};
    int failRegister = -1, failRevoke = -1, throwRevoke = -1;
    std::vector<unsigned> revoked;
    std::function<void()> onRegister, onRevoke;
    Token Register(Event event) {
        auto i = static_cast<unsigned>(event);
        if (static_cast<int>(i) == failRegister) throw std::runtime_error("register");
        assert(!live[i]);
        live[i] = true;
        if (onRegister) onRegister();
        return static_cast<Token>(i); // token 0 is valid
    }
    bool Revoke(Event event, Token token) {
        auto i = static_cast<unsigned>(event);
        assert(token == static_cast<Token>(i) && live[i]);
        if (onRevoke) onRevoke();
        if (static_cast<int>(i) == throwRevoke) throw std::runtime_error("revoke");
        if (static_cast<int>(i) == failRevoke) return false;
        live[i] = false;
        revoked.push_back(i);
        return true;
    }
};
int main() {
    constexpr Owner owner = 42, other = 43;
    { ElementEvents e(owner); Backend b;
      assert(e.Attach(other,b)==Result::WrongThread && e.Outstanding()==0);
      assert(!e.CanRelease(other));
      assert(e.Attach(owner,b)==Result::Complete && e.Outstanding()==4);
      assert(e.Attach(owner,b)==Result::Busy && !e.CanRelease(owner));
      assert(!e.Dispatch(other,[]{ assert(false); }));
      unsigned hits=0;
      assert(e.Dispatch(owner,[&]{ ++hits; assert(!e.Dispatch(owner,[]{assert(false);})); }));
      assert(hits==1);
      assert(!e.Dispatch(owner,[]{throw std::runtime_error("callback");}));
      assert(e.Detach(other,b)==Result::WrongThread && e.Outstanding()==4);
      assert(e.Detach(owner,b)==Result::Complete && e.CanRelease(owner));
      assert((b.revoked==std::vector<unsigned>{3,2,1,0}));
      assert(e.Detach(owner,b)==Result::Complete);
      assert(!e.Dispatch(owner,[]{assert(false);})); }
    // Every registration failure position; reverse rollback, no fake token.
    for(int fail=0;fail<4;++fail) { ElementEvents e(owner); Backend b;
      b.failRegister=fail;
      assert(e.Attach(owner,b)==Result::Failed && e.CanRelease(owner));
      assert(b.revoked.size()==static_cast<unsigned>(fail));
      for(unsigned i=0;i<b.live.size();++i) assert(!b.live[i]); }
    { ElementEvents e(owner); Backend b; b.failRegister=3; b.failRevoke=1;
      assert(e.Attach(owner,b)==Result::Outstanding && e.Outstanding()==1);
      assert(!e.CanRelease(owner) && !e.Dispatch(owner,[]{assert(false);}));
      b.failRevoke=-1;
      assert(e.Detach(owner,b)==Result::Complete && e.CanRelease(owner)); }
    { ElementEvents e(owner); Backend b;
      b.onRegister=[&]{ assert(!e.Dispatch(owner,[]{assert(false);})); e.RequestStop(); };
      assert(e.Attach(owner,b)==Result::Stopping && e.CanRelease(owner));
      assert(b.revoked.size()==1); }
    { ElementEvents e(owner); Backend b;
      assert(e.Attach(owner,b)==Result::Complete);
      assert(e.Dispatch(owner,[&]{ assert(e.Detach(owner,b)==Result::Busy); assert(!e.CanRelease(owner)); }));
      assert(!e.Dispatch(owner,[]{assert(false);}));
      b.failRevoke=0; b.throwRevoke=2;
      b.onRevoke=[&]{ assert(e.Detach(owner,b)==Result::Busy); assert(!e.Dispatch(owner,[]{assert(false);})); };
      assert(e.Detach(owner,b)==Result::Outstanding && e.Outstanding()==2);
      assert(!e.CanRelease(owner));
      b.failRevoke=b.throwRevoke=-1;
      assert(e.Detach(owner,b)==Result::Complete && e.CanRelease(owner)); }
    { ElementEvents e(owner); Backend b; e.RequestStop();
      assert(e.Attach(owner,b)==Result::Stopping && e.CanRelease(owner)); }
    std::cout<<"PASS ElementEvents: owner, reverse rollback at each position, zero token, exceptions, reentrant stop, retained revocation failures, retry, idempotent detach\n";
}
