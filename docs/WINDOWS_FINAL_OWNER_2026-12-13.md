# Final integrated owner report — 2026-12-13

Source SHA-256 declared by owner: `7c79be3a1b2002df857ae3b5eb236e0e91cfa90b6ece430f219c1ea20f6c5f0c`; matches the distributed artifact. No independent measurement of installed binary. Environment previously evidenced: Windows 11 build 26300.10251 AMD64, Windhawk 2.0.0-beta.1. No new environment details or logs supplied in this round.

| ID | Scenario as reported | Status |
|---|---|---|
| 01 | Criação e exclusão | PASS (owner) |
| 02 | Renomeação | PASS (owner) |
| 03 | Edição de texto | PASS (owner) |
| 04 | Configurações | PASS (owner) |
| 05 | Qualidade visual | PASS (owner) |
| 06 | Compatibilidade | PASS (owner) |
| 07 | Desativação durante edição | PASS (owner) |
| 08 | Interrupção da inicialização | PASS (owner) |

Probe updated: N01–N07 PASS / BUILD_PASS / RUN_PASS, prior log and six verified hashes in WINDOWS_NATIVE_EARLY_FIT_OWNER_2026-12-13.txt. Previous normal hot attach and unload evidence in WINDOWS_FIRST_FRAME_OWNER_2026-12-13.md and WINDOWS_FIRST_FRAME_HOT_ATTACH_2026-12-13.txt. UX-01 pass is owner-reported perceptual behavior, not compositor frame measurement. Earlier first activation failure, resolved by restart and not reproduced in the complementary test, is retained.

**Disposition:** requested eight final scenarios 8/8 PASS (owner report). The report does not establish individual IME languages, every DPI/monitor combination, interruption at a particular symbol-resolution phase, unresponsive apartment behavior, or exhaustive 56-case coverage. Do not convert the historical blank matrix to PASS. E01 actual runtime load evidenced, compiler transcript absent; E02 restart/hot attach confirmed; E03 perceptual reopen approved, exact repetitions not established; E06 scale/monitor subcases not enumerated. No stable Windhawk or ARM64 result. Normal cleanup success is not a failure-path proof.

No source changes required by this report. Do not ask to repeat the eight scenarios or the probe without relevant changes. Remaining work: original screenshot, review of residual cleanup risks and optional hooks, CI and reviewer acceptance. See SUBMISSION_HANDOFF.md.
