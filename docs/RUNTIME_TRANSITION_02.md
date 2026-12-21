# PR #8629 — Runtime Transition 02 — 2026-12-11

**Status: CANDIDATE / NOT FOR SUBMISSION.** Current source hash: `a6b5c498ea3f5bc2dd829e2dec7aa337e0368205d138488b0b78bbebd77f944a`. Baseline: integral Developer Runtime Transition 01, SHA-256 ZIP `eac7841542864a4015ffbe628afe2387f6f829bb80ad40ddd70162516bafd3ff`, matching User source SHA `a5fd0a778e0da4976e99eca19b4f7af610fc16fa6eadecc7ef8dd4773284248a`. CRC and Developer manifest verified before changes. No cumulative reconstruction required. Work in clean separate directory. Source hash is the candidate identifier, not a new catalog version.

## Owner's Windows evidence (prior baseline)

Windows 11 Pro 26H2, OS build 26300.10251; Windhawk 2.0 beta 1, identified from owner screenshots. Seven owner-reported PASS: compile, hot enable, Explorer restart, settings while Win+Tab open, disable while open, disable during rename, long-name persistence. Exact installed source SHA, architecture, DPI, monitors, other mods, length tested and logs not available. `TVPRO ABI verified`: not checked on prior baseline. Not a test of this transition. Beta not stable; stable-host gate remains open. The formal 56-row CSV remains NOT_RUN.

## Actual change and limits

- Removed five name/text symbol candidates, trampolines, vtable checks and detached-control calibration (no corresponding generic calls or implementation-`this` conversion remain). Private symbol candidates: 13 -> 8 relative to reviewed CI Fix; 5 root and 3 Show. Removed message-retrieval hook in Transition 01. Root/Show signatures unchanged, module annotations kept.
- Root hooks capture only weak FrameworkElement references on the owning thread; no tree walk, fitting or cap write from capture. Show hooks only arm discovery; `Window::Current` fallback restricted to recorded Show thread. The exact name/class/parent tests in `FindGrid` remain authoritative for modifications. No external code copied; reviewed the Task View Customizer example for the `VirtualDesktopBar` anchor concept. The new code is original, not a port of its event handlers.
- Breadth-first anchor search prioritizes the desktop strip over unrelated overview descendants. Per-thread/epoch admission 8 (Show)/4 (fallback); search 12/6; per-root search <=3, 500ms apart; search/walk bounds 2,000 nodes / 12 ms on Show, cross-thread anchor search 128 nodes / 4 ms; walk only proven bar, or during native session fallback root proven to contain a native card. Three initial walks or explicit invalidation, 500ms spacing, max one search/walk per work pass. These are cooperative limits, not a bound on the duration of a single WinRT call. Cross-thread fallback remains intentionally small, may miss deeply nested roots. New/late cards need Windows testing.
- Per-target observation of text/environment limited to 16 records and 5ms per 100ms, with text mismatch deduplication, exact comparison up to 4,096 units and length-only beyond that (no adaptive measuring beyond limit). No new background timer or retained XAML event callbacks. Existing Request, layout sample/readback, property ownership, weak-target disposal, rename cap safe restoration, config and native measurement retained. Root and target records heap-owned, UI resolution on owner thread.
- Outermost DispatchMessageW return only for XAML work. Pre-dispatch path records IME state only; recursive dispatch does not run Pump. This does NOT eliminate all nested/modal-loop risk, since a new outermost dispatch can occur in a modal loop. DispatchMessageW, LoadLibraryExW, WorkGate, bounded target observation, Tick and timed restoration remain. Event subscriptions, owner-thread synchronous revocation and unload safety gate are not implemented. No claim of compliance with full R2.
- AMD64, ID, 3.0.11, 27 settings and six profiles preserved. Do not select x86-64 until retained signatures/ARM64 compilation are evaluated. No changes to FitEngine, Profiles, Geometry, NativeMeasure, Ownership, WeakTarget, RenameLimit or Settings. `Target` change is observation state/deduplication, not fitting algorithm. No actual screenshot yet; styled artwork remains excluded from catalog. No remote operation performed.

## Local validation evidence

See `../EVIDENCIAS_RUNTIME_TRANSITION_02.txt`. All 12 GCC, 12 Clang and 12 ASan/UBSan portable programs ran to completion; separate Python suite 77/77. The combined runner timed out after entering Python (sanitizer Python printed OK); final process summary was not captured. No Windows or ARM64 integrated compile. Source line count 3433 -> 3426 versus Transition 01: scope and unsafe entry paths were reduced, but total source length and overall runtime architecture are not yet materially simplified. No claim of publication readiness.

## R1–R5 gates

| ID | Current status |
|---|---|
| R1 | Prior baseline 7/7 owner-reported, candidate NOT_RUN; stable host, full logs and exact source hash pending. |
| R2 | PARTIAL: six broadly scoped hooks removed across transitions; one global message hook and observation/polling remain. Next implement and validate native element events and safe synchronous owner-thread detach; do not claim solved. |
| R3 | Related mod rationale documented, maintainer/author acceptance not confirmed. |
| R4 | AI artwork removed from local catalog README; real before/after URLs still missing. |
| R5 | AMD64 retained; evaluate native ARM64 compile and symbols with revised integration. |

## Focused candidate Windows gate (NOT_RUN)

Record source SHA, winver, Windhawk version, CPU architecture, DPI, monitor count, other mods disabled, and complete logs. Save work; test on a non-critical session. If discovery fails or Explorer becomes unstable, disable mod; restart Explorer if needed. Do not report a PASS on the basis of screenshots or historical baseline. If stable Windhawk cannot run, report that explicitly.

| Test | Result | Acceptance |
|---|---|---|
| T02-01 Compile candidate in Windhawk 2.0 beta 1 and current stable | NOT_RUN | Actual integrated C++/WinRT compile; no unsupported imports/signatures. |
| T02-02 Enable with Explorer running, open/reopen Task View | NOT_RUN | Logs CAPABILITY root>0 / READY, ROOT and TARGET; labels fit on both initial and subsequent opens. |
| T02-03 Explorer startup/sign-in and first Win+Tab | NOT_RUN | Bootstrap with late-loaded DLLs, no need for unrelated mods, normal Explorer startup. |
| T02-04 Many desktops; create/delete after 8 s using mouse and keyboard | NOT_RUN | All labels, including newly materialized cards, fit; no first-card-only behavior. |
| T02-05 Rename immediately and after 8 s; paste/IME/focus | NOT_RUN | Default MaxLength raised on correct control; no lost characters or IME interruption; text/tooltip refresh, no loop. |
| T02-06 Long names, same-length replacements, external rename while open | NOT_RUN | Refit on text changes; unchanged mismatch not repeatedly scheduled; exact long-name behavior recorded. |
| T02-07 Resize/DPI/monitor changes and switch profile with Task View open | NOT_RUN | Ownership restore/reapply; no layout flicker or stale fit. |
| T02-08 Disable while open / active long rename, re-enable | NOT_RUN | Correct property restoration or explicit safe cap deferral; END diagnostics, no crashes, no text loss. |
| T02-09 Alt+Tab, tray, taskbar, Snap layouts, Explorer modal windows | NOT_RUN | No visual modifications or noticeable latency; collect observed logs. |
| T02-10 Rapid opening/closing, settings, disable during bootstrap | NOT_RUN | No crash, hang, stale roots or unsafe cleanup; record cold/warm behavior. |

## Next action

Gate: compile and exercise T02-01–10, especially root discovery without generic hooks. Keep previous source as rollback reference. Once the new discovery path is confirmed, replace dispatch-based invalidation with SizeChanged/Loaded/TextProperty/TextChanged scoped events, ensure token rollback on partial registration, synchronous revoke/restore on the owner thread and no callback after DLL unload. Do not use a timeout as proof of safe delegate removal; do not release apartment-owned UI state from another thread. Re-evaluate architecture and capture unmodified screenshots only after the final runtime is qualified. Continue the same PR #8629. No personal-repo restructuring in this cycle.
