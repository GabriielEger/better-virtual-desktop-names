# Fourth Review Closeout — 3.0.11 (17/12/2026)
- R4-01/T3-01e: prazo por owner morto de 1 s para witnesses não zero; abandono explícito e diagnóstico, sem mascarar risco ou liberar registros off-thread.
- R4-04: includes consolidados e remoção dos guards modulares somente na geração single-file.
- R4-02/03: roteiro de contato externo, README com referências aos originais e PR atualizado; publicação e confirmação externa pendentes.
- Preservados: 27 defaults, seis perfis, fitting, limite de entrada, IME, escopo Win+Tab, XAML adapters e probe, recuperação de owner vivo, versão/ID. Scroll não integrado.

## 3.0.11 — Native probe interruption diagnostics and successful qualification (2026-12-15)
- Classify Windows `STATUS_CONTROL_C_EXIT` (`0xC000013A`) separately from compiler/probe failures, for both signed and unsigned return-code representations; record explicit `BUILD_INTERRUPTED` / `RUN_INTERRUPTED` markers and reject interrupted logs.
- Subsequent exact-candidate Windows run passed BUILD_PASS, N01–N10, delivery fence, eight S_OK removal readbacks and RUN_PASS. Preserve the full log and executable hash in `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`. This qualifies the isolated native probe only; integrated Explorer/Windhawk log and external review gates remain pending. No mod runtime or settings changes in this documentation/evidence cycle.

# Changelog

## 3.0.11 — Empty Owner Ledger Hardening (2026-12-17)
- Intake full predecessor Windhawk log: three READY, two END, 17 empty dead states misclassified in first END and second clean; no update errors or abandonment.
- Reap signaled empty restored owner ledgers before the 32-state cap; distinguish EMPTY_DEAD cleanup from unresolved / nonempty / live-witness failures. Preserve recorded restoration failures. No new hooks or event registrations.
- Isolated probe input bytes unchanged; focused new runtime retest pending. SCROLL-01 deferred because native drag input must be qualified and overlap reviewed.

## 3.0.11 — Third Review Scheduling Hardening Candidate (2026-12-13)
- Fix a deferred ListView binding request that could be cleared before its cooldown expired or lose its only owner timer. Schedule only on eligible roots, defer inline passes, bind on a due owner pass and cancel on ineligible roots.
- Preserve prior lifecycle, adapter, engine, settings and user-visible documentation decisions. New source and probe policy hash; only this candidate needs the planned Windows round.
- No new native or remote evidence. Residual lifetime limitation remains; not a universal unload fix.

## 3.0.11 — Third Review Consolidated Candidate (2026-12-13)
- Remove self-DLL retention, guard and obsolete orphan-image docs. Add secondary private endpoint and scoped shutdown recovery, dead-owner witness checks, weak sources, conditional narrow list discovery and deferred binding. Persistent executable witnesses remain a fail-closed release gate.
- Remove unused production/test instrumentation, runtime assertions, redundant logs/includes, use RAII settings and typed hooks, remove tv3 setting prefixes with offline migration; preserve 27 defaults. Correct ARM64 wording.
- Add isolated N08–N10, strict new evidence verifier, real screenshot pair export and manual author-contact draft. Windows/CI NOT_RUN; no remote action.

## 3.0.11 — Third Review Draft (2026-12-13)
- Preserve runtime and probe byte-for-byte; record owner probe PASS, one observed clean unload/hot reactivation and three explicit functional PASS confirmations. Strict two-cycle log remains partial. Draft handoff prepared with disclosed limitations; no remote action.

## 3.0.11 — Resubmission Evidence Gate (2026-12-13)
- Preserve exact second-review runtime and native probe. Add optional offline evidence checker and focused regression collection, reject stale/truncated logs, document manual-only gate. New Windows qualification NOT_RUN. No remote action.

## 3.0.11 — Second Review Cleanup Candidate (2026-12-13)
- Remove two unresolved optional symbols and ABI-slot route. Distinguish real dead owner and unsolicited endpoint loss from synchronous cleanup; fence callbacks and retain inactive image/record only on exceptional unjoined paths. New native gate probe and portable policy tests. Windows NOT_RUN for this candidate; maintainer review required. Correct ARM64 wording; retain image and settings.

## 3.0.11 — Draft resubmission with owner-approved comparison (2026-12-13)
- Restore disclosed AI-assisted before/after comparison per owner request. No runtime/settings changes. R4 acceptance, exceptional cleanup and external review remain open. Draft export requires explicit acknowledgment.

## 3.0.11 — Final owner qualification and submission preparation (2026-12-13)
- Eight integrated scenarios PASS by owner; no additional logs. Preserve known-good source and probe; consolidate current review response, actual log excerpt, and manual submission procedure. Screenshot, exceptional cleanup risk and external review remain open.

## 3.0.11 — Updated native probe qualification (2026-12-13)
- Owner BUILD_PASS / N01–N07 PASS / RUN_PASS for updated early event adapter. All six input hashes verified. Evidence transcribed with personal paths omitted. Documentation only, integrated source unchanged. Exceptional integrated cases and publication gate remain open.

## 3.0.11 — First Frame qualification consolidation (2026-12-13)
- Documentation/evidence only. Same source hash; owner confirms no visible delay and hot attach/normal cleanup; raw log and partial gate disposition preserved. No new runtime build, no submission.

## 3.0.11 — First Frame Diagnosis Candidate (2026-12-13)
- Owner reports unchanged hover dependency on previous candidate; UX-01 FAIL, no per-case results or logs supplied.
- Fix consumed-but-blocked private wake and failed-post lifecycle state. Prime proved root event subscriptions before first private endpoint dispatch. Recognize TaskViewTimeline/RootGridElement/VirtualDesktopBar directly, with bounded template fallback and reserved slots for canonical roots.
- Add optional native content setter and caller-filtered IFrameworkElement Loaded registration forwarder with exact ABI slot guard; availability on target build unconfirmed. No global message, text/name or loader hooks. New source/geometry diagnostics; Windows and unload NOT_RUN.

## 3.0.11 — Hover Independence Candidate (2026-12-13)
- Owner: Early Fit still displays native style until pointer enters a desktop card. UX-01 FAIL, individual fields NOT_RUN.
- Preserve root Loaded subscription across unload with weak source; explicit owner Show invalidation; bounded materialization retries and native desktop-bar class detection.
- New diagnostic routes; Windows integrated tests pending. No new hooks, no changes to fitting engine or adapter probe.

## 3.0.11 — Early Fit Candidate (2026-12-13)

- Owner reports UX-01 FAIL on previous event runtime; E01–E12 individually NOT_RUN. Wake known owners before Show; subscribe to realized unloaded controls within discovery session; fit on proven-root discovery and scoped owner events, retaining deferred fallback/IME. Short bounded discovery retries, timing and geometry diagnostics. Updated native probe requires fresh N01–N07; integrated Windows and unload safety remain unqualified. Not for submission.

## 3.0.11 — Event Runtime Candidate (2026-12-13)

- Integrate qualified event adapter; replace global message dispatch and text polling with scoped owner-thread events and a private endpoint. Early first-fit and retained appearance target UX-01. x86-64 metadata. New Windows runtime NOT_RUN; synchronous cleanup may block on failed revocation. A and B prior results recorded.


## 3.0.11 — Probe qualification correction (2026-12-11)

- Developer-only: correct Win32/XAML macro conflict and strengthen evidence checks for per-source deferred text work, reload, pending invalidation and post-detach activity. No production code changes. Windows gates remain NOT_RUN.

## 3.0.11 — Windows Qualification Kit (T03 source unchanged)

- Developer-only automatic discovery of installed MSVC and SDK, launcher for isolated XAML probe, unique evidence log and strict N01–N07 output validation.
- Probe attempts both detach operations even if one fails. No production integration, Windows execution or publication.


## 3.0.11 — Native Event Preparation (T03 source unchanged)

- Developer-only native event binding and checked ABI removal, callback-lifetime witness and deferred reason coalescer; isolated XAML Islands probe N01–N07 plus MSVC/SDK runner.
- Portable new/affected tests executed; native build/run NOT_RUN (no Windows SDK or runtime). No production integration or publication. T03 gate unchanged.

## 3.0.11 — Event Preparation (T03 source unchanged)

- Developer-only event-token lifecycle prototype and mock qualification; no native events registered.
- Focused T03 Windows record validator binds verdicts to source SHA-256. No new runtime, no Windows results, no publication.


## 3.0.11 — Runtime Transition 03 (local test candidate)

- Removed global DLL-load interception and message-dependent bootstrap. Cancellable worker backoff (125–1,000 ms); retry transient partial module acquisition after releasing the partial reference.
- Install the remaining global dispatch hook only when native symbol capability is present. Added bootstrap and shutdown regressions; no Windows qualification or new callback registrations.
- Preserve all fitting, discovery, layout, ownership and settings from T02; event migration and safe revocation remain open.

## 3.0.11 — Runtime Transition 02 (local test candidate)

- Removed five generic name/text hooks and ABI calibration; retained five root and three Show symbol candidates, exact target validation and safe failure.
- Deferred discovery through weak root references; bounded breadth-first anchor search, per-epoch budgets, localized target observation, outermost-dispatch-only visual work and pre-dispatch IME bookkeeping without XAML writes.
- Kept 27 settings, six profiles, fitting algorithm, ownership semantics, AMD64 restriction, ID and version. Event subscriptions and synchronous owner-thread detach remain unresolved.
- Recorded the owner's baseline results with Windows/Windhawk versions; updated portable contracts and local test gate. No Windows qualification of this revision, no remote update.

## 3.0.11 — Publication candidate

- New public name: Better Virtual Desktop Names.
- Enter longer desktop names by default (256 UTF-16 units); adjust the limit or switch it off in Settings. Existing saved preferences are preserved.
- Clearer descriptions, bilingual user guides and settings labels; same adaptive fitting behavior.
- No change to the native rename policy, fitting engine or stored desktop names.

## 3.0.10 — Final Handoff (same executable source)
- Re-extract and verify the distributed ZIP, re-run all 24 portable C++ programs, all 12 sanitizer programs and 65 Python contracts; exercise submission generation end to end with discarded synthetic inputs. No runtime changes.
- Reject ZIP special members (symlink, FIFO, directory) even if payload hashes match; regression test and current external-mod distribution guidance.
- Mandatory manifest and deterministic source verification before submission generation; metadata-only edit check; reject case-insensitive release file collisions.
- Validate the 56-scenario Windows regression record without changing it or treating deferred acceptance as executed testing.
- Check the exact distributed source before running tests, refusing stale/tampered amalgamation without overwriting it; add a regression test for this failure mode.
- Re-run complete portable and sanitizer suites; preserve all settings, hooks and C++ bytes. Final handoff instructions and external release gates clarified.

## 3.0.10 — Submission Candidate (local package)
- Decimal settings now use Windhawk 2.0 numeric controls with official `#!` compatibility markers; Windhawk 1.7.3 retains text-field fallback.
- Contextually irrelevant controls are conditionally hidden in Windhawk 2.0; code-side validation/clamping remains authoritative.
- Added compile-time process-shutdown audit for static/thread-local storage; no non-trivial global destructor is introduced.
- Replaced the always-zero retained-entry counter with truthful `uncleanedThreadStates` and `disposedThreadStates` diagnostics.
- Preserved all 27 defaults, six profiles, fitting priority, mod ID, architecture and native behavior.
- Updated bilingual user guidance, release checklist, regression matrix and technical references.
- Release packaging: SHA-256 inventory and ZIP verifier, deterministic LF source output and mandatory public author name and screenshot URL for submission. Added tests for tampering, extra files, overwrite prevention and invalid URLs; reconciled documentation and evidence.

## 3.0.9 — Release Candidate (local package)
- Checked weak-target reference with agile weak-object fallback; no deliberate Entry abandonment, no UI resolution off the owner thread.
- Shutdown and configuration guard refinements, dead-state release outside registry lock, diagnostic for in-flight symbol resolution, late bootstrap wake fallback.
- Independent deferred rename cap restoration, length-aware HSTRING comparison and stale IME focus fallback.
- Exact fit-budget cache matching, close-button same-cell reservation and one confirmed legibility fallback when a reduced font remains trimmed.
- Explicit GPL-3.0-only metadata, submission draft tool, updated audit and Windows matrix; no new profiles, parameters or dependencies.
- Real Windows integration, hung UI recovery and author metadata remain release conditions.

## 3.0.8 — Functional Refinement (development candidate)
- Preserve native typography in Width only; validate explicit font overrides against native height; classify normal-size combined wrap correctly.
- Bounded late discovery, root/parent/DPI environment observation, one recapture per environment revision, close-button geometric reservation, explicit-width fallback for Auto cells.
- Actual-trim tooltip tied to text/revision, ownership conflict check; no renderer-to-layout feedback or repeated correction.
- Focused-editor input observation, bounded rename retries, defer cap restore while long text is active, suspend editor shrink during observed IME composition.
- Value-only property restoration (no retained boxed XAML/DP references), rollback on partial setter failure, reduce retained weak-reference payload.
- Bounded text/fit-cache resources; tested real config, ownership and rename adapters with mocks; all settings/defaults retained. Remaining A03/A04 and Windows evidence documented.

## 3.0.7 — Release Hardening (development candidate)
- Event-driven shell and late DLL bootstrap; official `WindhawkUtils::HookSymbols` with exact baseline signatures and capability gating.
- Atomic work barrier; thread identity, bounded state, settings snapshot and conditional restoration with failure reporting.
- Removal of redundant general enable/log options (27 remaining, unchanged defaults); native Windhawk controls; `amd64` scope.
- Source formatting, deterministic assembly, new lifecycle mock and concurrency tests; all 40 audit findings tracked; Windows matrix deferred.
- Remaining P0: true unload safety under stalled UI, author metadata; real bootstrap/symbol integration still unverified. No feature expansion.

## 3.0.6 — Approved user baseline
Extended optional rename input; six profiles, native margin preservation and strict four-stage fit from 3.0.5 retained. Baseline source not overwritten. See archived 3.0.6 audit for detailed history and identified gaps.
