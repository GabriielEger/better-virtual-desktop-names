# First Frame Diagnosis — owner evidence, 2026-12-13

Source SHA-256 (candidate artifact verified locally; installed binary/source not independently hashed by owner): `7c79be3a1b2002df857ae3b5eb236e0e91cfa90b6ece430f219c1ea20f6c5f0c`.
Windows 11 build 26300.10251; Windhawk 2.0.0-beta.1 x86-64 (log lines 561–564). Actual owner reports: “Tudo funcionou certinho dessa vez”; subsequent qualification: “só funcionou depois de dar um restart no explorer”; complementary test: “Funcionou tudo certo.” UI result for hot activation and deactivation: PASS/PASS. Do not transfer prior probe/T03 results to this source.

## Evidence
Raw complementary log: `WINDOWS_FIRST_FRAME_HOT_ATTACH_2026-12-13.txt` (Developer only, not for PR upload). SHA-256 `4de342c25e4de44c121448102ef25e95761cb09e525287ef9ab82cc3297e49db`; 1551 lines. Previous log shows no SHOW_REQUEST or fitting in old PID 5284 and successful operation after restart in PID 57176; initial failure not reproduced in the complementary test. No claim of uniquely established root cause.

| Lines | Event | Observation |
|---|---|---|
| 1–10 | Show before disable | PID 43656; proved timeline primed before load, native Show succeeds |
| 549–556 | Disable | BeforeUninit 95 ms; owners 3996, 56612 report callbacks revoked and restored=1; END updateErrors=0, uncleanedThreadStates=0, disposedThreadStates=2 |
| 560–564 | Re-enable | Same PID 43656; candidate version 3.0.11 |
| 738–765 | Capabilities | Optional direct setter and Loaded forwarder unavailable; five root hooks |
| 793 | READY | xaml=5 host=3 resolve_ms=1141 |
| 829–841 | Show after enable | Same PID 43656, success |
| After 841 | Fitting | New FIRST_FIT and EARLY_FIT; verification and rename cap |

Totals: 264 FIT (132 label, 132 editor), 264 EARLY_FIT, 132 VERIFY (all trimmed=0), 132 RENAME_LIMIT (native=50, effective=256); 12 FIT overflow=1. Counts are log occurrences, not unique elements. No DWM frame timing, no proof all strings fit. Normal successful unload does not prove failure-path quiescence. Prior 74-second symbol resolution wait remains an operational risk. Two optional symbols absent in tested build, not proven redundant on other builds. No changes to production source or symbols in this consolidation.

## Gate disposition
- UX-01: PASS owner, no perceptible delay after restart and hot reactivation; first compositor frame not measured.
- E01: PASS runtime load evidence, build transcript not supplied. E02: PASS for observed restart and hot reactivation, initial failure retained as historical observation. E03: PARTIAL (repeat opening reported/logged, full prescribed timing not independently established). E11: PARTIAL: ordinary disable/re-enable after use passed, open/active long rename/failure cases not established.
- E04–E10 and E12: NOT_RUN as individual formal cases for this hash. Subsequent updated Early Fit N01–N07: PASS; separate evidence in `WINDOWS_NATIVE_EARLY_FIT_OWNER_2026-12-13.txt`. Prior isolated result applies only to original probe.
- Stable Windhawk and ARM64 runtime/build: unqualified; exact source hash should be verified on owner machine. R1/R2 not closed globally. R3 external overlap acceptance pending, R4 actual unmodified screenshot pending, R5 x86-64 metadata already present, compatibility pending.
- Next: remaining focused E cases (especially E07/E11/E12), stable Windhawk if available, capture real screenshot, review scope/necessity of optional hooks and cleanup risk before updating PR #8629. Preserve this known-good source; changes require targeted retest. No remote action.
