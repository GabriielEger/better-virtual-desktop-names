// Windhawk does not call Wh_ModUninit when Explorer itself exits. Every object
// with static or thread storage must therefore have a destructor that is safe
// under the loader lock after the other threads and XAML apartments are gone.
// Resource-owning Registry/ThreadState instances are heap-owned behind raw
// pointers and are explicitly destroyed during normal mod unload. At process
// exit the OS reclaims their memory without running their destructors.
// These assertions prevent future edits from silently adding a non-trivial
// global/thread-local destructor to the mod.
#define TV3_ASSERT_TRIVIAL_STORAGE(name)                                      \
    static_assert(std::is_trivially_destructible_v<decltype(tv3::name)>,      \
                  #name " must remain trivially destructible at process exit")

// Heap owners must remain pointers, never direct global instances.
TV3_ASSERT_TRIVIAL_STORAGE(registry);
TV3_ASSERT_TRIVIAL_STORAGE(local);
TV3_ASSERT_TRIVIAL_STORAGE(workGate);

// Root hook tables and deferred discovery state.
TV3_ASSERT_TRIVIAL_STORAGE(rootGet);
TV3_ASSERT_TRIVIAL_STORAGE(rootPut);
TV3_ASSERT_TRIVIAL_STORAGE(switcherCallerModule);
TV3_ASSERT_TRIVIAL_STORAGE(rootGetHooks);
TV3_ASSERT_TRIVIAL_STORAGE(rootPutHooks);
TV3_ASSERT_TRIVIAL_STORAGE(discoveryErrors);
TV3_ASSERT_TRIVIAL_STORAGE(showThreadEpoch);
TV3_ASSERT_TRIVIAL_STORAGE(sourceTraceEpoch);
TV3_ASSERT_TRIVIAL_STORAGE(sourceTraceCount);

// Session, work and discovery state.
TV3_ASSERT_TRIVIAL_STORAGE(stopping);
TV3_ASSERT_TRIVIAL_STORAGE(nativeReady);
TV3_ASSERT_TRIVIAL_STORAGE(scrollEnabled);
TV3_ASSERT_TRIVIAL_STORAGE(generation);
TV3_ASSERT_TRIVIAL_STORAGE(discovered);
TV3_ASSERT_TRIVIAL_STORAGE(appliedErrors);
TV3_ASSERT_TRIVIAL_STORAGE(rootHits);
TV3_ASSERT_TRIVIAL_STORAGE(rootTraces);
TV3_ASSERT_TRIVIAL_STORAGE(wakeTraces);
TV3_ASSERT_TRIVIAL_STORAGE(scrollTraces);
TV3_ASSERT_TRIVIAL_STORAGE(scrollMoveTraces);
TV3_ASSERT_TRIVIAL_STORAGE(sessionUntil);
TV3_ASSERT_TRIVIAL_STORAGE(sessionEpoch);
TV3_ASSERT_TRIVIAL_STORAGE(lastBegin);
TV3_ASSERT_TRIVIAL_STORAGE(inside);
TV3_ASSERT_TRIVIAL_STORAGE(eps);

// Hook trampolines, bootstrap handles and host function pointers.
TV3_ASSERT_TRIVIAL_STORAGE(showTask);
TV3_ASSERT_TRIVIAL_STORAGE(showGaming);
TV3_ASSERT_TRIVIAL_STORAGE(showSwitcher);
TV3_ASSERT_TRIVIAL_STORAGE(endpointInstance);
TV3_ASSERT_TRIVIAL_STORAGE(recoveryMessage);
TV3_ASSERT_TRIVIAL_STORAGE(recoveryRequest);
TV3_ASSERT_TRIVIAL_STORAGE(recoveryTarget);
TV3_ASSERT_TRIVIAL_STORAGE(recoveryDepth);
TV3_ASSERT_TRIVIAL_STORAGE(endpointDepth);
TV3_ASSERT_TRIVIAL_STORAGE(endpointAtom);
TV3_ASSERT_TRIVIAL_STORAGE(bootstrapStop);
TV3_ASSERT_TRIVIAL_STORAGE(bootstrapThread);
TV3_ASSERT_TRIVIAL_STORAGE(xamlReference);
TV3_ASSERT_TRIVIAL_STORAGE(hostReference);
TV3_ASSERT_TRIVIAL_STORAGE(bootstrapDone);

#undef TV3_ASSERT_TRIVIAL_STORAGE
