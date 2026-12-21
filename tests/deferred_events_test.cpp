// SPDX-License-Identifier: GPL-3.0-only
#include "../experimental/DeferredEvents.hpp"
#include "../experimental/CallbackWitness.hpp"
#include "../experimental/ElementEvents.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <memory>
using namespace tv3events;
int main() {
    DeferredEvents q;
    unsigned posts = 0, runs = 0;
    auto post = [&]{ ++posts; return true; };
    assert(!q.Drain([](auto){ assert(false); }, post));
    assert(q.Invalidate(1, post) && q.Invalidate(2, post));
    assert(posts == 1 && q.Pending() == 3);
    assert(q.Drain([&](auto mask){
        assert(mask == 3); ++runs;
        assert(q.Invalidate(4, post));
        assert(!q.Drain([](auto){ assert(false); }, post));
    }, post));
    assert(posts == 2 && q.Pending() == 4 && q.Posted());
    assert(q.Drain([&](auto mask){ assert(mask == 4); ++runs; }, post));
    assert(runs == 2 && !q.Posted() && !q.Pending());
    assert(!q.Invalidate(8, []{ return false; }));
    assert(q.Pending() == 8 && !q.Posted());
    assert(!q.Retry([]()->bool{ throw std::runtime_error("post"); }));
    assert(q.Pending() == 8 && q.Retry(post));
    assert(!q.Drain([](auto){ throw std::runtime_error("update"); }, post));
    assert(q.Pending() == 8 && !q.Posted());
    assert(q.Retry(post));
    assert(q.Drain([&](auto mask){ assert(mask == 8); q.Stop(); }, post));
    assert(q.Stopped() && !q.Busy() && !q.Pending());
    assert(!q.Invalidate(1, post) && !q.Retry(post));
    assert(!q.Drain([](auto){ assert(false); }, post));
    { DeferredEvents duringPost;
      auto synchronous = [&]{ assert(!duringPost.Drain([](auto){assert(false);}, post));
                              return false; };
      assert(!duringPost.Invalidate(1, synchronous));
      assert(duringPost.Pending()==1 && !duringPost.Posted());
      assert(duringPost.Retry(post));
      duringPost.Stop(); }
    { CallbackWitness<4> witness;
      auto life = witness.New(0);
      auto retained = life;
      life.reset();
      assert(witness.Live()==1);
      bool rejected=false;
      try { (void)witness.New(0); } catch (const std::logic_error&) { rejected=true; }
      assert(rejected);
      retained.reset();
      assert(witness.Live()==0);
      auto again = witness.New(0);
      auto another = witness.New(3);
      assert(witness.Live()==2);
      again.reset(); another.reset();
      assert(witness.Live()==0); }
    // Integrate token ledger with witness: even a successful removal result
    // cannot authorize release when a native source retains its delegate.
    { struct Backend {
          CallbackWitness<4> witness;
          using Life = decltype(witness.New(0));
          std::array<Life,4> retained{};
          Token Register(Event e) {
              auto i = static_cast<unsigned>(e);
              retained[i] = witness.New(i);
              return i;
          }
          bool Revoke(Event e, Token) {
              auto i = static_cast<unsigned>(e);
              if (i != 2) retained[i].reset();
              return true; // simulated successful HRESULT, retained delegate
          }
      } backend;
      ElementEvents ledger(7);
      assert(ledger.Attach(7, backend) == Result::Complete);
      assert(backend.witness.Live() == 4);
      assert(ledger.Detach(7, backend) == Result::Complete);
      assert(ledger.CanRelease(7) && backend.witness.Live() == 1);
      assert(!(ledger.CanRelease(7) && !backend.witness.Live()));
      backend.retained[2].reset();
      assert(ledger.CanRelease(7) && !backend.witness.Live()); }
    std::cout << "PASS deferred events: coalescing, nested drain, enqueue/update failure, retry, stop and retained delegate witness\n";
}
