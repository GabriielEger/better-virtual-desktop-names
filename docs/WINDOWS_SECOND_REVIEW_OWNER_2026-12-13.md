# Second review — owner qualification, 2026-12-13

Candidate source SHA-256: `90178d3d8a9b1f7137354d7968ca1de252f327596ce7cb2b6d84fbe96ff31a3f` (package verified; installed file hash not independently measured). Owner provided complete probe log after initial toolchain detection NOT_RUN; personal command paths omitted in `WINDOWS_SECOND_REVIEW_PROBE_2026-12-13.txt`, otherwise substantive lines preserved. Six input hashes match; SDK 10.0.26100.0, MSVC 14.52.37025, Windows 11 AMD64 26300, C++20 x64. BUILD_PASS / N01–N07 / delivery fence / eight S_OK / RUN_PASS. This is an isolated process, not Explorer fault-path qualification.

Runtime attachment `WINDOWS_SECOND_REVIEW_RUNTIME_2026-12-13.txt` is byte-identical to uploaded log (SHA-256 `357563f68936926bb60a8506322b91d769d75d13419e3aaaf8ba2cf8584b5a47`), 1407 physical lines, PID 43656 throughout. Historical build 26300.10251 / Windhawk 2.0.0-beta.1 from earlier owner log; current runtime excerpt does not repeat version banner. No new compiler transcript or installed binary hash. New source-specific line numbers and retainedThreadStates match the candidate.

- Lines 1–5: both owners acknowledged `callbacks=revoked restored=1`; END discovered=288 updateErrors=0 uncleanedThreadStates=0 disposedThreadStates=2 retainedThreadStates=0.
- Lines 6–16: five content hooks, three host hooks, READY 3.0.11 xaml=5 host=3. No unresolved optional hook registration.
- Lines 40–52 and 811–824: two Show requests, successful Show results. 144 label FIT, 144 editor FIT, 288 FIRST_FIT, 288 EARLY_FIT, 144 VERIFY (all trimmed=0), 144 rename-limit applications 50→256. 24 overflow=1 (stage 5 labels); not proof of truncation. No CLEANUP ORPHAN or CLEANUP BLOCKED in supplied excerpt. FIRST_FIT latency is not DWM first-frame measurement.
- Strict verifier: probe passes; runtime rejected with `END without complete READY/show/fitting and owner acknowledgments.`. The excerpt starts during cleanup and contains just one END and one READY; no full two-cycle trace. This remains PARTIAL for automated evidence, not an observed runtime failure.

| Focused scenario | Disposition | Basis |
|---|---|---|
| Compilation and initialization | PASS (runtime load) | READY 5/3; no independent compiler transcript |
| Reopen without perceptible delay or mouse dependency | PASS (owner) | explicit owner confirmation; Show and FIT logs support operation |
| Create desktops and rename long names | PASS (owner) | explicit confirmation; log shows cap application, not actual keystrokes |
| Ordinary unload | PASS (observed cleanup) | both ACKs and END; log does not independently identify editing state |
| Disable while actively renaming | PASS (owner) | explicit confirmation: no hang or undue text loss; no separately identified END |
| Hot reactivation | PASS (observed) | same PID, END then READY and FIT |

Owner exact follow-up: “Win+Tab funciona sem atraso visual e sem depender do mouse. PASS”; “Criação de desktops e renomeação de nomes longos funcionam corretamente. PASS”; “Desativação durante uma renomeação ativa funciona sem bloqueio ou perda indevida de texto. PASS”. No observations supplied.

Disposition: manual functional regression supported; strict two-cycle evidence remains incomplete. At owner's request prepare a **Draft** resubmission for external review with this limitation disclosed, not formal release or LOG_STRUCTURE_PASS. No need to repeat successful functional tests for this draft; retain request for missing trace if required by reviewers or strict final gate. No Windows fault injection, stable Windhawk runtime, other builds or ARM64 claimed. No acceptance of retained-image fallback, overlap or illustration claimed. New CI and third AI review pending; no /ready-for-reviewer until resolved/accepted. No remote changes.
