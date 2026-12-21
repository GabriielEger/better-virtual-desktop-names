# Windows evidence intake — Third Review Scheduling Hardening — 2026-12-15

## Candidate identity

Integrated source SHA-256: `420707df2ee049b9139ddc103868aba1f46ed45ec17368be289387c1e18e3158`.
Windows reported: Windows 11 build 26300.0, AMD64. Toolchain found: MSVC 14.52.37025, C++/WinRT SDK 10.0.26100.0, x64.

The ten source hashes recorded by the owner's probe log were compared with the exact Developer candidate in this package: **10/10 match**. This confirms the intended probe inputs; it does not mean the probe built or ran.

## Original Before/After screenshots

Both original WebP files were received and preserved byte-for-byte under `evidence/`.

| Capture | Dimensions | Bytes | SHA-256 |
|---|---:|---:|---|
| Before | 752 × 271 | 9450 | `8d9992517fff46bf3ac4f9d2f13b0bb8c51a559d5cf2e4b89e8bd48ff9d69b78` |
| After | 753 × 257 | 10654 | `4bcc2cba528edb51276bbb79516930eb2432dcb2b45893971f0d5c55f7737ea1` |

Visual comparison: the Before capture shows truncation/ellipsis in the longer desktop names; the After capture shows the complete names. The screenshots are unmodified. Their canvas dimensions differ slightly (1 px in width and 14 px in height); no resizing or cropping was applied. The approved AI-assisted presentation image remains a separately disclosed secondary illustration.

The originals are not yet represented by public RAW URLs in the PR. Upload these two files to the owner's image repository and obtain direct `raw.githubusercontent.com` URLs before inserting them into the mod README and PR description.

## Native event probe — first attempt interrupted (superseded by later PASS)

The compiler was invoked and printed `native_event_probe.cpp`, then returned `3221225786` (`0xC000013A`, `STATUS_CONTROL_C_EXIT`). The log ends at this point.

Missing required evidence:
- no `BUILD_PASS` or executable SHA-256;
- no invocation of `native_event_probe.exe`;
- no N01–N10 results;
- no delivery-fence result;
- no eight `S_OK` removal readbacks;
- no `RUN_PASS`.

Interpretation: the **MSVC compiler process was interrupted during the build step** (commonly by a console control event such as Ctrl+C or process/session termination). This is not a C++ diagnostic and does not establish a source-code failure. It is also not a successful build or probe run. Re-run `QUALIFICAR_XAML_WINDOWS.cmd` without interrupting the console and preserve the complete log through `RUN_PASS`.

## Native event probe — successful rerun, PASS 2026-12-15

The subsequent complete log is preserved at `evidence/NATIVE_EVENT_PROBE_PASS_2026-12-15.txt`. It identifies the same integrated source candidate `420707df2ee049b9139ddc103868aba1f46ed45ec17368be289387c1e18e3158`. All ten input hashes were compared with the packaged files and match exactly (10/10).

Environment: Windows 11 build 26300.0, AMD64; MSVC 14.52.37025, C++20, C++/WinRT SDK 10.0.26100.0, x64.

- `BUILD_PASS`; executable SHA-256 `0eb8249f9ab92b710b9d2adfd1c5b519f31abe26170ada423cdd311977868770`.
- N01–N10 all PASS.
- Delivery fence while delegates retained: PASS.
- N05 four event removals: label and editor HRESULT `0x00000000` for each (eight successful readbacks).
- Both process exit codes are zero; final `RUN_PASS` present.
- Log SHA-256 `d699974a9ac7d5cafed2200a98256a00c33481dd793ed133f87d4576e875c390`.
- The probe-only `check_probe()` evidence validator accepted the complete log and returned the expected executable hash. The combined probe+runtime validator was not run to completion because a complete current Windhawk runtime log is still missing.

This PASS supersedes the earlier interrupted attempt for the native-probe gate. The interrupted log remains in the package as historical diagnostic evidence. **Scope limitation:** the probe runs in an isolated process and explicitly does not qualify Explorer, Windhawk installation, integrated mod runtime, two-cycle unload/re-enable behavior, or exceptional owner-death cleanup.

## Integrated Windows qualification

The owner reports that the remaining manual qualification tasks were completed. No full Windhawk runtime log or per-case T3-W01–T3-W10 result table was attached in this turn. Therefore record these as **owner-reported complete, runtime log pending**, not independently verified PASS. Do not reuse earlier-source logs as proof of this candidate.

## GitHub PR #8629 — read-only inspection

At inspection time:
- PR state: `open`, `draft=true`, `mergeable=false`;
- base: `main`;
- head repo/branch: `GabriielEger/windhawk-mods:add-better-virtual-desktop-names`;
- head commit: `f37d76fdf508be5e38125f9168605e45ae0b92c8`;
- changed files: only `mods/task-view-desktop-name-fixes.wh.cpp`;
- CI runs on that old head commit: three runs returned `success`;
- the local candidate source hash `420707...` is not yet on the PR branch;
- no inline review threads were returned; the latest AI review is the 2026-12-13 review attached to `f37d76f`.

No remote repository or PR changes were made in this session. The CI success belongs to the old head, not to the local candidate.

## Remaining gates

1. Provide the full Windhawk runtime log for the exact source candidate, showing two complete disable/re-enable cycles and a third READY/SHOW/FIT activation in the same Explorer PID. Run the combined evidence validator only after this log is available; current T3-W01–T3-W10 statuses remain owner-reported until then.
2. Host the two original screenshots in the owner's public image repository and provide both verified RAW URLs; retain the stylized illustration only as a disclosed secondary image. The original bytes are already preserved locally.
3. Record the actual status/link/reply for the Task View Customizer author contact if it was sent. Do not claim contact or acceptance without evidence.
4. Resolve the exceptional dead-owner/live-delegate unload policy with an explicit maintainer-facing rationale. Current policy is conservative: persistent live witnesses on a dead owner can keep cleanup waiting; no self-image reference or timeout-as-success is used. This is a real design trade-off, not a documentation-only issue.
5. Only after the above, update the single-file PR branch manually, refresh PR description, rerun CI and `/ai-review`; `/ready-for-reviewer` remains a later gate.

The native probe gate is PASS. The third-review/resubmission gate and publication are not complete.

## Probe runner follow-up — 2026-12-15

The portable runner now recognizes Windows `STATUS_CONTROL_C_EXIT` (`0xC000013A`) in either signed or unsigned 32-bit form and records `BUILD_INTERRUPTED` or `RUN_INTERRUPTED`, not `BUILD_FAIL`/`RUN_FAIL`. It exits with code 130, preserves the original process exit code in the log, and never emits `BUILD_PASS` or `RUN_PASS` for an interrupted phase. The evidence validator explicitly rejects interrupted logs. This is a diagnostic/qualification-tool correction only; it does not change the mod runtime or turn the existing interrupted attempt into a pass. The native Windows probe still must be rerun.

## Pull request refresh — read-only, 2026-12-15

Current GitHub metadata for PR #8629: state `open`, `draft=true`, `mergeable=true`, head branch `add-better-virtual-desktop-names`, head commit `f37d76fdf508be5e38125f9168605e45ae0b92c8`, base `main`, one changed file. `mergeable=true` is only GitHub's merge-conflict metadata; it is not review approval or publication readiness.

The current head file `mods/task-view-desktop-name-fixes.wh.cpp` has blob `b5719cc20b03322cb90afb5ae8ac45c62d17655f`, still contains `RetainImageForOrphan`/`retainedImage`, and does not contain the current `PlanListProbe` policy. The PR description is also stale: it describes the earlier `90178...` candidate, a 7-case probe, the old retained-image fallback, and says ARM64 is unsupported. The local candidate is source SHA-256 `420707...`; it is not on the PR branch. No remote writes were performed. After all gates, the PR file and body both need a manual update; retain exactly one changed `.wh.cpp` file.


## PR #8629 — latest read-only refresh after native probe PASS (15/12/2026)

- PR remains `open`, `draft=true`, `merged=false`, GitHub `mergeable=true`; base `main`. `mergeable=true` only indicates GitHub's merge-conflict assessment.
- Head branch `add-better-virtual-desktop-names`, commit `f37d76fdf508be5e38125f9168605e45ae0b92c8`; the local candidate source `420707...` is still not pushed.
- `Files changed`: exactly one file, `mods/task-view-desktop-name-fixes.wh.cpp`.
- Latest review submissions and inline review threads returned empty; the third AI review remains in the PR conversation comments (10 total comments).
- Three GitHub Actions runs attached to the old head were completed successfully: two `PR mod validation`, one `Mod compatibility check`. These results do not apply to the local candidate.
- Combined commit status returned no separate status entries.
- No remote writes, comments, branch updates, `/ai-review`, `/ready-for-reviewer` or merge were performed.


## Supersession — 17/12/2026
The full Windhawk log for `420707df…` has been received. It does not pass the strict gate (17 empty dead owners misclassified in the first END; second END clean). See `docs/WINDOWS_RUNTIME_INTAKE_2026-12-17.md`. Current integrated source `1dc35efb20c31fcb30330ac1de659fe6f517170021403c27f4caf01eb6a916e7`; native probe inputs unchanged; focused retest pending. Earlier statements about the missing predecessor log are historical.
