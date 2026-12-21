# Native XAML qualification — current candidate

**PASS on Windows for the current source — 15/12/2026.** BUILD_PASS, N01–N10, delivery fence, eight S_OK removal readbacks and RUN_PASS; all ten input hashes match the integrated candidate. Full log: `../evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`. This is an isolated XAML host, not Explorer/Windhawk runtime qualification. For a future source change, rerun `QUALIFICAR_XAML_WINDOWS.cmd` in the Developer package (native x64 MSVC/SDK and Python required). Runner discovers installed tools; never installs SDKs or touches Explorer. `--build-only` is not RUN_PASS.

The isolated probe requires 10 distinct ordered case markers, delivery fence between N04 and N05, eight ABI removal readbacks, final marker and successful exits. N08/N09 execute before host disposal and are reported after N07. N10 exercises the exact production RecoveryTransport in a disposable Win32 process, not Explorer. No persistent/global hook. Probe/source inputs and SHA-256 are recorded automatically.

| ID | Criterion | Current result |
|---|---|---|
| N01–N04 | Native subscriptions, Loaded/SizeChanged, early/deferred text, reload | PASS |
| fence | Delivery stops even while delegates remain registered | PASS |
| N05–N07 | Owner-thread revocation and witnesses, no post-detach work, host disposal | PASS |
| N08 | Unparented weak source expires without retained delegates; ledger releases | PASS |
| N09 | Supported ListView container mutations and Unloaded; revoke and no callbacks after detach | PASS |
| N10 | Temporary thread-scoped hook recreates private window, synchronous cleanup, repeat, dead-owner rejection | PASS |

Neither a native probe PASS nor a portable mock proves all Explorer fault paths. See `../docs/THIRD_REVIEW_RESOLUTION.md` and `../TEST_PLAN.md`. Do not deliberately hang or kill Explorer's UI threads. Prior probe evidence remains in docs.

## Histórico anterior (não descreve o candidato atual)


# Native event preparation — Developer-only, not linked into Windhawk

## Current status

`ElementEvents.hpp` is the previously qualified portable token ledger. The next step is now implemented as source in `NativeElementEvents.hpp`, `DeferredEvents.hpp`, `CallbackWitness.hpp` and `native_event_probe.cpp`. The native adapter and host have **not** been compiled or run on Windows; only the portable pieces have been compiled and exercised. The integrated T03 source and `src/` are unchanged. Do not copy these headers into the Windhawk mod or present this as R2 resolved.

### What is implemented

- Exact owner-thread check using an open live thread handle, TID and PID; private same-thread HWND used for queued invalidation, not a hook or subclass in Explorer. The test host owns and destroys this endpoint; a production endpoint must separately prove its identity and lifetime (PID/TID alone do not exclude HWND reuse).
- Bind `Loaded`, `SizeChanged`, `Unloaded`, `TextBlock::TextProperty` via `RegisterPropertyChangedCallback`, or `TextBox::TextChanged` on the confirmed source. Four tokens per element; labels and editors use different Text removal APIs. Strong projected references retain the exact element and ABI interfaces while registered.
- Use the SDK-defined `IFrameworkElement`, `ITextBox`, `IDependencyObject2` interfaces for HRESULT-returning removal; do not guess vtable offsets or use private implementation pointers. `winrt::impl::abi<Interface>::type` is a generated C++/WinRT implementation detail and must be compiled against the actual SDK/Windhawk headers. On a failed removal, retain the exact token. A successful HRESULT is not sufficient on its own: a per-delegate weak lifetime witness must also be expired before local release.
- Failed/throwing registration rolls back already acquired tokens in reverse order; token zero is valid. If a failed registration nevertheless leaves a delegate retained without a token, local release is blocked; this is an adapter failure, not an excuse to erase its state.
- Callback state is shared rather than capturing a raw adapter pointer. Raw invocations are counted even if rejected by the owner/stop gate. Callbacks only record reason bits and request a private message; no fitting or XAML property writes inside the handler. The deferred coalescer merges reasons, rejects nested drain, retains pending work if posting/update fails, and blocks new work on stop. No timer/delegate is owned by the coalescer. A failed post requires explicit owner retry; it does not silently lose the reason.
- The owner-thread token ledger still blocks registration/dispatch/revoke from the wrong owner, suppresses registration/revoke reentrancy and retains failed tokens. `CanRelease` plus witness expiry is a **local necessary condition**, not global callback quiescence, module unload permission or proof that the destructor of a delegate has returned on every possible thread. The host must separately join synchronous callers, drain/destroy the transport and establish native quiescence.

## Native qualification host — historical adapter description (N01–N07)

`native_event_probe.cpp` creates an independent Windows desktop XAML Island containing an ordinary TextBlock and TextBox. It never loads a mod into Explorer, changes virtual desktops, installs hooks, writes settings or uses network resources. It tests actual event dispatch, a synchronous owner-thread message and exact token revocation. The window is transient. A failed/blocked probe exits only this disposable EXE; the runner has finite timeouts. **Do not copy its Fail/ExitProcess policy into a Windhawk mod.**

Prerequisites: Windows 11 interactive desktop, Python 3, and an installed Visual Studio C++ Build Tools/MSVC with a Windows SDK containing C++/WinRT and XAML Hosting headers. **Double-click `QUALIFICAR_XAML_WINDOWS.cmd` at the Developer root.** The runner uses the current native developer environment if valid; otherwise it discovers existing Visual Studio installations using `vswhere` and calls their `VsDevCmd.bat` in a child process. It does not install anything or change your system-wide environment. If the tools are missing, it returns NOT_RUN and records the reason. The new discovery branch has portable mock tests; actual Windows execution is still required.

Alternatively run from any command prompt at the Developer root:

```powershell
python tools/run_native_event_probe.py
```

Optional `--log "..\native-event-probe.txt"` selects a new file outside the project; no overwrite. By default the runner creates a unique temporary evidence directory and prints the log path; send this log even if compilation fails or the SDK is unavailable. `--build-only` checks compilation/linking only. The runner records source hashes, SDK/compiler, target architecture and executable hash, compiles in a temporary directory, and executes only the isolated EXE. It requires all seven distinct PASS N01–N07 markers in order, the final probe marker, no FAIL marker and zero exit code for RUN_PASS. Linux is rejected with NOT_RUN before creating a log. The probe attempts both element revocations independently even if the first fails. No SDK installation or downloads are performed by the runner.

| ID | Native criterion | Status in this delivery |
|---|---|---|
| N01 | Eight actual subscriptions across both controls; witnesses retained | NOT_RUN |
| N02 | Loaded and SizeChanged on both controls | NOT_RUN |
| N03 | Label property and editor text events; early owner notification, local label style write and deferred work | NOT_RUN |
| N04 | Unloaded/reloaded elements still recognized | NOT_RUN |
| N05 | Foreign-thread detach rejected; owner detach acknowledged after checked HRESULTs and expired witnesses | NOT_RUN |
| N06 | No raw event invocation, early notification or deferred work after detach under controlled changes and pump | NOT_RUN |
| N07 | Private window and XAML host disposed | NOT_RUN |

A probe PASS is **not** an Explorer test, not evidence that the same Windows build provides the private Task View symbols, not a proof of unload in arbitrary Explorer modal/reentrant/hung threads, and not a substitute for R1. The test uses an owned private window that remains alive until its synchronous sender joins. This is intentionally narrower than the target shell. There is no timeout-as-success path.

## Remaining production integration gates

1. Test T03's discovery and fitting once (10 cases in `docs/WINDOWS_T03_RECORD.csv`, source hash `0093917d4a3a7cb25134412ddd93fafe591580cad6fa7d0022536a534bcd9cac`). Existing seven PASS belong to the earlier pre-transition baseline. Preserve exact source identity and session logs.
2. Qualify the native adapter/host against real Windows headers and runtime using the N01–N07 probe. Qualify C++/WinRT compatibility with the Windhawk compiler as part of actual integration. SDK/harness failure is a real blocker, not a reason to skip a gate.
3. Integrate only after these checks: retain specific Show/root discovery; create a private owner-thread endpoint only on proven Task View threads/roots; bind verified targets and handle lifecycle/recycling/late cards, root visibility and settings invalidation. Coalescing alone does not replace geometry/readback retries, IME safety or late discovery. Schedule those bounded tasks via owner transport without global DispatchMessageW; no perpetual unrelated tree walks. Preserve ownership and fitting behavior. Dispose endpoints after detaching handlers and ensuring all callback/transport entries have finished.
4. Qualify shutdown in the *actual* Windhawk contract. Snapshot live owner identities without holding registry locks across synchronous sends; stop new attaches, join worker, revoke tokens on their owners, restore properties separately, drain queued work, confirm no delegate or transport survives unload. A hung or dead UI thread remains a production integration design/qualification blocker; no blanket assertion that SendMessageW, SendMessageTimeoutW, or UnhookWindowsHookEx alone proves all native code returned. Do not pin the DLL indefinitely, terminate Explorer, or make an indefinite UI wait a hidden fallback. This design is not activated in T03.
5. Remove global DispatchMessageW, transitional ProbeTracked/Tick polling and obsolete counters only when replacement is actually complete. Reassess `x86-64` and ARM64; compile target architectures, document real runtime evidence. Final Windows gate and capture original before/after screenshots, then commit to PR #8629 and request `/ai-review`.

**Stop rule for development:** do not generate further unchanged-runtime documentation-only/prototype cycles in lieu of T03 and native qualification. Next cycle must use real Windows results or resolve a concrete independently verifiable implementation issue; no closure marker while R2 integration remains open.

## References (API research; not proof of compilation)

- Microsoft, XAML Islands C++ Win32 host: https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/xaml-islands/host-standard-control-with-xaml-islands-cpp
- Microsoft, RegisterPropertyChangedCallback: https://learn.microsoft.com/en-us/uwp/api/windows.ui.xaml.dependencyobject.registerpropertychangedcallback
- Microsoft, UnregisterPropertyChangedCallback: https://learn.microsoft.com/en-us/uwp/api/windows.ui.xaml.dependencyobject.unregisterpropertychangedcallback
- SDK historical generated declarations (IFrameworkElement, IDependencyObject2): https://raw.githubusercontent.com/tpn/winsdk-10/master/Include/10.0.16299.0/winrt/windows.ui.xaml.h (consulted for interface identification; no code copied; actual SDK compile pending)
- Windhawk mod lifetime: https://github.com/ramensoftware/windhawk/wiki/Mod-lifetime
- Microsoft: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-unhookwindowshookex and https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessagetimeoutw

- Microsoft, installed MSVC toolchain discovery: https://github.com/microsoft/vswhere/wiki/Find-VC ; https://learn.microsoft.com/en-us/visualstudio/ide/reference/command-prompt-powershell
