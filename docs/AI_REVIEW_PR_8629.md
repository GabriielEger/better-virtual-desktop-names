# PR #8629 — first AI review — 2026-12-11

**Estado vigente — Third Review Draft (13/12/2026).** Fonte `90178d3d8a9b1f7137354d7968ca1de252f327596ce7cb2b6d84fbe96ff31a3f` preservado integralmente. Probe atualizado N01–N07 + delivery fence PASS, seis hashes verificados. Runtime READY 5/3, fitting e unload/reativação no mesmo PID observados; três confirmações funcionais finais PASS do proprietário. Evidência automatizada estrita de dois ciclos continua PARCIAL (um END e um READY no trecho). Preparação de ressubmissão em Draft autorizada pelo proprietário, com limitação explícita; não representa aprovação final. Retenção excepcional, overlap e imagem dependem de decisão externa. Ver `docs/WINDOWS_SECOND_REVIEW_OWNER_2026-12-13.md` e `docs/SUBMISSION_HANDOFF.md`.

## Histórico anterior (não descreve o candidato atual)


> **Atualização — correção do probe de qualificação:** requisitos N03–N06 reforçados contra falso PASS; conflito de macro Win32/XAML prevenido. Sem alteração do fonte T03, sem PASS Windows novos. Gates anteriores permanecem abertos. Detalhes em `experimental/README.md` e `EVIDENCIAS_PROBE_CORRECTION.txt`.

> **Windows Qualification Kit:** R2 continua OPEN; facilitada a execução dos gates reais por `QUALIFICAR_XAML_WINDOWS.cmd`. O probe não injeta no Explorer. Resultados sintéticos dos testes de automação não são evidência nativa. R1 e R5 continuam abertos.


> **Native Event Preparation:** R2 permanece OPEN. Adapter XAML nativo, fila de invalidação e teste isolado escritos; sem compilação/execução Windows, sem integração ao runtime. T03 permanece idêntico e sem PASS informados. [Critérios N01–N07 e gates restantes](../experimental/README.md).

> **Follow-up Event Preparation:** R2 permanece OPEN. Ledger portátil de eventos e rollback implementado e testado em mock, sem integração Windows; fonte T03 idêntico. Gate T03 com registro de 10 casos vinculados ao hash, todos NOT_RUN. [Detalhes](RUNTIME_TRANSITION_03.md).


Original review and migration register. Current transition status: see [Runtime Transition 03](RUNTIME_TRANSITION_03.md) and the [owner report](WINDOWS_BASELINE_OWNER_REPORT_2026-12-11.md). Review refers to commit `f6effe6` (as reported in the supplied review); local baseline is Developer CI Fix 3.0.11, SHA-256 of integrated source `3fdb9ec7bc17909181b831fac30606d2c6e6c9a8a7baba42719a04ca1c1e9a8b`. Remote commit equivalence not independently established. Original review preserved in AI_REVIEW_PR_8629_ORIGINAL.md. Personal repository redesign explicitly deferred. Do not open a second PR.

## Action register

| ID | Finding | State / acceptance |
|---|---|---|
| R1 | Windows runtime | Owner requested round complete: 8/8 final, UX, hot attach, normal unload PASS; native probe 7/7 PASS. Build 26300.10251, Windhawk beta 1; stable and other builds untested. See current final owner report and PR log excerpt. |
| R2 | Heavy Explorer integration | Major refactor implemented and normal/active-edit unload and startup interruption owner-approved; exceptional blocking risk remains (no proof for unresponsive owners or cold symbol resolution). Five root and three host hooks observed; two optional candidates absent. Second review candidate removes the two optional routes and addresses dead/lost endpoints via fenced inactive retention; see SECOND_REVIEW_CLEANUP.md. Historical Windows results do not qualify the new runtime. |
| R3 | Catalog overlap | LOCAL documentation updated, external decision OPEN. Task View Customizer explicitly discussed in English/Portuguese and PR draft. Option 1 proposed, not guaranteed; option 2 (offer contribution) available, recommended to clarify acceptance before investing in redesign. No contact made. |
| R4 | Screenshot | OPEN. Owner explicitly requested retaining the AI-assisted comparison. Reinserted with clear disclosure for draft review only; no claim of original screenshot. Request reviewer acceptance; replace if required. |
| R5 | Architecture | PARTIAL: x86-64 metadata already implemented. x64 runtime observed; ARM64 build/runtime not qualified, do not claim support beyond metadata. |

## Historical runtime migration design — see current register above

1. Capture current baseline behavior and logs first (including negative results). Retain tested pure fitting policies, configuration defaults/keys, geometry and ownership semantics. Do not change all subsystems at once.
2. Keep scoped Show triggers and only required root discovery hooks. Record UI thread/window identity during valid Task View discovery; perform deferred UI-thread discovery rather than XAML writes during arbitrary native calls. No global DispatchMessageW/PeekMessageW monitoring. Limit tree walks to relevant Task View roots, not unrelated taskbar/Alt+Tab islands. Ensure hot-enable and Explorer-start discovery do not depend on generic name hooks. Review the cited Task View Customizer implementation and its license/provenance before adapting any code.
3. Replace generic get/put_Name, get/put_Text and calibration with subscriptions on confirmed target controls: Loaded, SizeChanged, Unloaded, TextProperty callback, TextChanged on editor. Track tokens and owner thread per control; deduplicate subscriptions; handle recycling and stale weak targets. Coalesce invalidations and use a reentrancy guard, not continuous polling. Explicitly design handling of delayed geometry/readback verification, tooltip updates, DPI and IME. Entry::Update currently depends on retries, geometry sampling and trim confirmation; simply replacing Tick with a single event callback will not preserve behavior.
4. Settings change: snapshot config without holding registry lock during thread marshaling; restore owned properties and revoke handlers on owner thread, then rediscover/reapply while Task View remains open. Use a synchronous, scoped RunFromWindowThread-style mechanism with validated HWND/thread identity. Handle destroyed windows and terminated threads. Do not use an uncancellable queued lambda or a timer whose executable callback can outlive module unload.
5. Before unload: block new discoveries, finish bootstrap worker, drain in-flight operations, revoke all event/property tokens and restore properties on their owner threads. Distinguish deferred MaxLength restoration from event-handler removal: no pending callback can survive DLL unload. For live unresponsive UI threads, timeout alone is not a safe unload proof. Establish actual supported unload contract before enabling callbacks; test disable during long edit without truncating user input, and document any native MaxLength residual. Avoid blocking a thread on itself or holding shared locks across synchronous dispatch.
6. Remove obsolete paths only after replacement is working: generic hooks, calibration, process-wide message hooks, polling and unnecessary heuristic state. Revisit bootstrap wakeups and late module loading after removing message-loop hooks. Update process-shutdown static audits, ABI symbol manifest, portable contracts and architecture documentation to reflect actual new behavior. A green historical test suite does not qualify new runtime.
7. Qualify local candidate: deterministic source, static invariants, GCC/Clang pure policies and sanitizer runs, Windows integrated build, stable Windhawk runtime tests, no residual event handlers, no unrelated UI regressions. Record actual build coverage and logs. Then add unmodified screenshot, push one coherent commit to same branch, update PR body and request /ai-review again. Keep human review pending.

## Original Windows baseline test template (historical; see separate owner report for reported results)

Save work and use a test session; disable other mods. Use current CI Fix source (same executable runtime as this documentation-only delivery). Record winver, stable Windhawk version, architecture, DPI, monitors, source hash and log settings. Mark each PASS/FAIL/NOT_RUN with observations; stop on instability, disable and restart Explorer if needed.

| Scenario | Result | Evidence |
|---|---|---|
| Compile and enable while Explorer runs; open Win+Tab | NOT_RUN | |
| Restart Explorer/sign in while mod enabled; open Win+Tab | NOT_RUN | |
| Change settings while Task View open | NOT_RUN | |
| Disable while Task View open; verify native appearance | NOT_RUN | |
| Disable during an active rename; verify no crash or data loss | NOT_RUN | |
| Rename using 256 / 4096 UTF-16 units; test save/reopen separately | NOT_RUN | |
| Verify saved long names after disabling | NOT_RUN | |
| Capture full TVPRO session logs (ABI verified yes/no) | NOT_RUN | |
| Before/after unmodified screenshots with same names, DPI and layout | NOT_RUN | |

See TEST_PLAN.md and WINDOWS_TEST_RECORD.csv for full 56-case matrix. Baseline evidence may guide redesign but does not qualify the revised runtime. Capture final screenshots with revised candidate.

## Proposed acknowledgement for the PR (not a claim of completed fixes)

Thank you for the detailed review. I agree that the Explorer integration and UI-thread lifecycle need closer attention. I am evaluating a narrower, event-driven design while preserving the adaptive fitting policy, with particular attention to synchronous handler revocation and restoration during unload. I will provide actual Windows build information, runtime logs and unmodified screenshots. I will also clarify the overlap with Task View Customizer and reassess the architecture declaration for the revised implementation. The current PR is not ready for human review yet.

Generated by AI. Model: GPT-6.2

## References

- https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods
- https://github.com/ramensoftware/windhawk/wiki/Creating-a-new-mod
- https://github.com/ramensoftware/windhawk/wiki/Mod-submission-review-process
- https://github.com/ramensoftware/windhawk-mods/blob/bff281f60053e7e24c90fe72825037066ab238e4/mods/task-view-customizer.wh.cpp
- https://github.com/ramensoftware/windhawk-mods/blob/bff281f60053e7e24c90fe72825037066ab238e4/mods/taskbar-labels.wh.cpp

No remote writes; no Windows compile/run; no claim of CI or manual review success.
