# PR #8629 — Runtime Transition 03 — 2026-12-11

**Atualização vigente (13/12/2026):** Gates históricos T03 encerrados por relato do proprietário em 13/12/2026 (10/10 PASS), conforme `WINDOWS_T03_OWNER_2026-12-13.csv`; UX-01 separado FAIL. T03 substituída para desenvolvimento pelo Event Runtime Candidate; resultados não transferíveis.

## Histórico anterior (não descreve o candidato atual)


> **Follow-up Native Event Preparation:** fonte T03 inalterado; gate 0/10. Adapter Windows e host isolado experimental em [experimental/README.md](../experimental/README.md), ainda NOT_RUN N01–N07. Não transferir aprovação do protótipo portátil ao Windows.

**CANDIDATE / NOT FOR SUBMISSION.** Source SHA-256 `0093917d4a3a7cb25134412ddd93fafe591580cad6fa7d0022536a534bcd9cac`. Developer T02 ZIP SHA-256 `f23da650834d0e2205a1796c37b0131ce48d99772518568e72a4de572b89c1ea`; User T02 ZIP SHA-256 `7f98aa0f20ce31f7bab671f41efefd41ea068df1bb6fc0cb4887887b696dac9b`. Original integrated source SHA-256 `a6b5c498ea3f5bc2dd829e2dec7aa337e0368205d138488b0b78bbebd77f944a`. Both ZIPs CRC checked, manifests verified, identical source confirmed before changes. No cumulative reconstruction; originals preserved.

## Actual scope
- Removed process-wide loader interception, loader trampoline, bootstrap wake event, shell-check timestamp and message-dependent bootstrap signal. Bootstrap starts with an immediate check, then waits on its stop event for 125, 250, 500, 1000 ms and capped 1000 ms intervals while dependencies are absent. Wait failure exits inactive; stop cancels wait. Module probing stops when resolving or exiting, not a persistent UI poll. If second module reference acquisition fails, release the first and retry. Module references stay valid through native hook removal.
- Global dispatch hook installed by worker only after at least one root and one Show symbol capability, before apply. Inactive/unsupported initialization no longer needs global dispatch. Stop joins worker; reassert nativeReady=false after join. No new XAML, timer or queued delegate. This is a smaller integration, not full R2 resolution. Dispatch-based observation and timed property restoration remain. New polling is confined to bootstrap worker and introduces a detection delay of up to one nominal wait interval, excluding scheduling and symbol resolution. If symbols fail, inactive; reopen Task View after READY. Real Windows startup/late-loading behavior is unverified.
- Eight private candidate signatures, target selection, fitting, geometry, measurement, ownership, rename, config, 27 settings and six profiles unchanged from T02. ID/version/AMD64 retained. No remote operation. T02 itself has no owner test results; no cumulative claim of Windows PASS for T01–T03. Prior baseline owner report 7/7 remains historical in the documented 26H2/26300.10251 + Windhawk 2.0 beta 1 environment.

## Next gate: one Windows run on T03 (includes T01/T02)
Record exact source SHA, Windows build, Windhawk version, CPU architecture, DPI, monitors and other mods. The formal 56-case CSV remains NOT_RUN. Save work; disable other mods, avoid a critical session. Abort on Explorer instability, disable mod and restart Explorer if needed. Stable Windhawk required for final release; report if unavailable. Do not look for ABI verified (removed in T02).

| ID | Test / acceptance | Result |
|---|---|---|
| T03-01 | Integrated compilation in current host; stable host before release | NOT_RUN |
| T03-02 | Hot enable with Explorer already running; READY then open/reopen Win+Tab; ROOT/TARGET and actual fitting | NOT_RUN |
| T03-03 | Explorer restart/sign-in with mod enabled; late module detection, READY; first Win+Tab, no crash | NOT_RUN |
| T03-04 | New/deleted cards after 8 s, mouse and keyboard, recycling; all labels fit | NOT_RUN |
| T03-05 | Immediate/late rename, paste, IME, names > native length; no input truncation or lost edits | NOT_RUN |
| T03-06 | Long and short label updates, tooltip, widths/scale and monitor change | NOT_RUN |
| T03-07 | Change profile/settings while open; restore old properties and apply new values | NOT_RUN |
| T03-08 | Disable while open and during rename; no crash, native appearance restored or residual cap explicitly reported; END and uncleanedThreadStates logged | NOT_RUN |
| T03-09 | Other Explorer surfaces unaffected (taskbar, Alt+Tab, Snap); repeated rapid opens/closes | NOT_RUN |
| T03-10 | Disable while WAITING or resolving symbols; no READY after teardown, no worker/hook execution after unload; cold/warm symbol cache if practical | NOT_RUN |

Logs requested: WAITING, CAPABILITY, INFRASTRUCTURE, READY, ROOT, TARGET, RENAME_LIMIT, VERIFY, CLEANUP, END; include entire session and errors. If fitting fails, preserve logs and report actual native behavior. Capture real before/after of final candidate, not old artwork. Do not report successful 4096-unit save without testing it.

## Event architecture acceptance contract — not implemented
Reviewer's proposed element events are a viable direction but not yet qualified. The current 2-second property restoration timeout cannot be reused as a delegate-revocation timeout. Before registering persistent event handlers, implement and compile an owner-thread dispatcher with validated window/process/thread identity and no queued executable callbacks left after unload. On each confirmed native element, keep one token per subscription and revoke on the owner thread, with separate statuses for registration, revocation, source destruction and layout restore. Failed registration rolls back only acquired tokens; failed revocation remains outstanding. Unavailable weak resolution is not proof of destruction. Late callbacks must not reenter mutation after stopping; no foreign thread waits while holding the registry lock. Verify native event signatures, coalescing, UI geometry samples and readback deadlines, IME, recycling, settings and unload. A hung UI thread must not leave any callback into unloaded code; establish and test a supported fail-safe lifecycle rather than indefinite UI-thread blocking or unsafe timeout. Until then no persistent subscriptions, Win32 callback timers or ad hoc thread hooks are enabled. Existing structural regression prevents their accidental activation; it does not prove future revocation correctness. Taskbar Labels' RunFromWindowThread and Task View Customizer's RunOnWindowThread are reference designs, not evidence of our safety. No external code copied.

## Local validation
79 Python tests, 12 GCC and 12 Clang programs; 3 affected programs tested under ASan/UBSan. See EVIDENCIAS_RUNTIME_TRANSITION_03.txt. No integrated Windows/ARM64 compile or runtime test. Current R1 pending; R2 partial; R3 rationale documented but external acceptance pending; R4 unmodified captures missing; R5 AMD64 pending reassessment. Do not push T03; next priority is one real Windows gate then event migration/owner-thread detach, final qualification and update same PR. No personal repo changes.


## Follow-up — Event Preparation (same T03 runtime)

No T03 Windows test results have been supplied. To avoid another unqualified runtime variant, the current integrated source, all `src/` modules and 27 settings remain unchanged. The next prerequisite has been implemented as a Developer-only portable prototype, `experimental/ElementEvents.hpp`, with explicit owner identity, per-event tokens, reverse rollback, failure-retaining revocation, stop/reentrancy suppression and release predicate. Its C++ test uses mock registration/removal, not XAML. See [prototype and remaining adapter requirements](../experimental/README.md). No native callback or dispatcher is wired. No claim that the remaining global dispatch hook or actual event lifecycle has been removed.

The focused gate is now available as `docs/WINDOWS_T03_RECORD.csv` (10 NOT_RUN). Copy it outside the package, record actual results, build, Windhawk, mods, settings, date, evidence and exact source SHA-256 as a `source_sha256=0093917d4a3a7cb25134412ddd93fafe591580cad6fa7d0022536a534bcd9cac` field within `settings` (semicolon-separated). Verify the actual file hash before recording it, e.g. PowerShell `Get-FileHash -Algorithm SHA256 .\task-view-desktop-name-fixes.wh.cpp`. Run `python tools/validate_windows_record.py "path/to/record.csv" --transition03` (add `--require-all-pass` only to check completeness). A validated record does not establish authenticity or stable host compatibility. The 56-case matrix is unchanged. No Windows PASS has been inferred. The gate need only be run once on the identical T03 integrated source, not on this documentation/prototype revision separately.

New validation: focused C++ program compiled and executed under GCC, Clang and Clang ASan/UBSan, all PASS; 82 Python tests PASS, including three new structural/evidence tests. Prior 12+12 portable C++ program results are historical T03 evidence; not reexecuted in this follow-up because no production source or prior C++ test changed. No Windows/ARM64 compile/run. No remote changes. Publication blocked as before.
