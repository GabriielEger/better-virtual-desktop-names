# PR #8629 — baseline Windows report and runtime transition 01

Date received: 2026-12-11. Source: owner report and readable screenshots subsequently supplied in the project conversation. Not independently witnessed or reproduced in this Linux environment. Windows 11 Pro, version 26H2, OS build 26300.10251; Windhawk v2.0 beta 1. This is a beta host, not proof of stable-host support. Exact installed source hash, CPU architecture, DPI, monitor configuration, other mods and logs are not recorded. No inference beyond the screenshots. Historical transition 01 record follows; current candidate: [Runtime Transition 03](RUNTIME_TRANSITION_03.md).

## Baseline report (owner-reported; not candidate qualification)

| Scenario | Reported result |
|---|---|
| Compile mod in Windhawk | PASS |
| Enable while Explorer is already running | PASS |
| Operation after Explorer restart | PASS |
| Change settings with Win+Tab open | PASS |
| Disable with Win+Tab open | PASS |
| Disable during rename | PASS |
| Long names persist | PASS |

`TVPRO ABI verified`: not checked. Log lines: not provided. Exact tested long-name length: not stated. No claim of successful 4,096-unit save, of complete property restoration, or of absence of regressions on other configurations. Preserve the 56-case formal CSV template unchanged: it requires traceable environment and evidence; this separate report preserves the owner's seven observations without claiming formal completion.

## Change in this candidate

- Removed the global PeekMessageW hook, trampoline, symbol lookup, and static storage assertion; DispatchMessageW and LoadLibraryExW remain. Infrastructure requires both remaining hooks. This eliminates mod-triggered XAML work from the PeekMessageW return path, not all possible reentrancy.
- The remaining dispatch-based pump, generic XAML hooks, calibration, root discovery heuristics and timed unload remain and are not approved by this change. No XAML callbacks were introduced. Possible regression: fewer opportunities for delayed fitting, startup discovery and property restoration if the relevant UI thread retrieves messages without dispatching them. Re-test on Windows before any remote update.
- Engine, geometry, ownership, settings, architecture (AMD64), ID and version remain unchanged. Keep version 3.0.11 as unpublished candidate; hash distinguishes revisions.
- Baseline local integrated source SHA-256 (AI Review 01; NOT proof of installed source): `9de5f9c6c60a6f8b433f2bdf9fb780db4034650dd478ce4520ca78abbec7c630`.
- Candidate integrated source SHA-256: `a5fd0a778e0da4976e99eca19b4f7af610fc16fa6eadecc7ef8dd4773284248a`.

## Remaining acceptance gates

1. Test this isolated transition locally: repeat the seven scenarios, plus rapid open/close, delay before tooltip/fit settles, rename with long text, settings update and disable while open, and confirm clean restoration in TVPRO END. Record build and Windhawk version. Do not use this intermediate revision for a new PR commit.
2. Replace the remaining generic discovery/dispatch hooks with scoped root discovery and per-element event invalidation. Design synchronous owner-thread detach before callbacks are introduced; retain property ownership and no-callback-after-unload guarantees. The review's architectural finding remains OPEN.
3. Re-evaluate x86-64 and explicitly record untested ARM64 if adopted.
4. Add the real unmodified before/after images to the canonical README using public raw URLs. Final images should reflect the revised runtime; do not reuse AI-styled art.
5. Resolve overlap acceptance, update the same PR and request /ai-review only when the combined candidate is qualified. Personal repository redesign remains deferred.

No remote writes. No Windows compilation or execution by the assistant.
