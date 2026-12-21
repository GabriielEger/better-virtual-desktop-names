# Process-shutdown audit — 3.0.10

**Current candidate note (13/12/2026):** see `SECOND_REVIEW_CLEANUP.md` for updated lost-owner fallback, delivery fence, removed optional hooks and pending Windows qualification. Earlier results and descriptions below are historical where they differ.

> Registro histórico da 3.0.10. Estado vigente: `../BUILD_STATUS.md` e `../START_HERE.md`.


## Why this audit exists

Windhawk does not call `Wh_ModUninit` when Explorer itself exits. Global and thread-local destructors still run during DLL detach, under the loader lock, after other process threads may already have been terminated and after COM/XAML apartments may have disappeared. The mod must therefore not depend on normal-unload callbacks to make static destructors safe.

Reference: https://github.com/ramensoftware/windhawk/wiki/Global-objects-and-process-shutdown (reviewed 2026-12-10).

## Current storage model

- Static and thread-local state consists of scalar values, raw handles/pointers, function pointers, enums, atomics, or arrays of those values.
- `registry` is a raw pointer to a heap-owned `Registry`; it is not a global `Registry` object.
- `local` is a thread-local raw pointer to a heap-owned `ThreadState`; it has no destructor.
- `Registry`, `ThreadState`, maps, entries, weak references and property snapshots are destroyed explicitly during normal `Wh_ModUninit`, after the work gate is idle and hooks have been removed.
- `ThreadState` holds only weak UI references. A resolved XAML object is local to the owner-thread operation and is not stored in global/thread-local state.
- The bootstrap worker uses a raw Win32 `HANDLE`, not `std::thread`. On normal unload it is signaled and joined before the DLL can be unloaded. At process exit, the OS terminates it and reclaims the handle with the process.
- No global `winrt::` projected object, `std::thread`, global container of XAML objects, or RAII wrapper that calls a subsystem teardown API is present.

At process exit, `Wh_ModUninit` is not expected to run. The heap-owned state is intentionally left for process reclamation rather than destructed from an arbitrary thread under the loader lock. This is not a normal-unload leak: normal unload explicitly deletes it.

## Compile-time guard

`src/ProcessShutdownAudit.inc` is part of the deterministic single-file build. It asserts that the current global/thread-local storage owners remain trivially destructible. A future change that adds a non-trivial global object must either redesign it as a trivially destructible token/handle or suppress its automatic destructor with `[[clang::no_destroy]]` and implement complete, correct-thread cleanup in `Wh_ModUninit`.

Do not add `[[clang::no_destroy]]` indiscriminately. It suppresses destruction on normal unload too; it is only appropriate when the type actually needs it and an explicit full release exists.

## Normal unload contract

1. `Wh_ModBeforeUninit` sets the stopping flag and closes admission to new work.
2. The bootstrap worker is signaled and joined. `HookSymbols` is synchronous and not cancellable; unloading while its code is executing is unsafe, so the wait can be longer than the initial diagnostic interval.
3. Owner threads are woken to restore properties on their own apartments.
4. The work gate is closed; `Wh_ModUninit` waits for all entered mod work to leave.
5. Heap-owned thread states and registry are explicitly destroyed; Win32 handles and module references are released.

A permanently blocked UI apartment or in-flight native call cannot be safely force-terminated. In that case the mod reports incomplete cleanup and prioritizes avoiding use-after-free or unloading code that is still executing.

## Regression checks

- `tests/test_process_shutdown_contract.py` checks the storage model, the compile-time audit inclusion, and explicit normal-unload destruction.
- `tests/run_tests.py` runs the portable suite. These tests do not simulate Windows loader-lock shutdown, COM teardown, or XAML apartment destruction.
- When reproducing on Windows, test graceful Explorer exit/sign-out/reboot separately from `taskkill /f`; force termination does not execute DLL destructors.
- Separately disable/re-enable the mod repeatedly and verify thread/handle counts return to baseline.
