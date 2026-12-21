# Documentation Index — Better Virtual Desktop Names

Central navigation map for architecture, testing, Windhawk PR submission, releases, and engineering evidence.

## Core Guides & Policies
- [README.md](../README.md) — Canonical English user guide (synced with embedded Windhawk mod README).
- [README.pt-BR.md](../README.pt-BR.md) — Brazilian Portuguese mirror.
- [AGENTS.md](../AGENTS.md) — Operational rules, build/test commands, and permanent release checklist.
- [SECURITY.md](../SECURITY.md) — Vulnerability reporting and supported versions.
- [START_HERE.md](../START_HERE.md) — Quick-start orientation for contributors.
- [CHANGELOG.md](../CHANGELOG.md) — Release history (Keep a Changelog format).
- [RELEASE_NOTES_v3.0.11.md](RELEASE_NOTES_v3.0.11.md) — Concise GitHub Release notes for `v3.0.11`.
- [ROADMAP.md](ROADMAP.md) — Living roadmap and post-publication milestones.
- [STATE.json](STATE.json) — Machine-readable repository structure and active gates.

## Architecture & Specifications
- [ARCHITECTURE.md](ARCHITECTURE.md) — Modular architecture, ownership model, and XAML lifecycle.
- [SCROLL_IMPLEMENTATION_2026-12-18.md](SCROLL_IMPLEMENTATION_2026-12-18.md) — Smooth native XAML scroll-anywhere & drag-to-scroll design.
- [OPERATIONAL_LIMITS.md](OPERATIONAL_LIMITS.md) — Supported Windows 11 x64 boundaries and graceful degradation.
- [PROCESS_SHUTDOWN_AUDIT.md](PROCESS_SHUTDOWN_AUDIT.md) — Unload/shutdown safety and callback witness accounting.
- [SETTINGS_MIGRATION.md](SETTINGS_MIGRATION.md) & [SETTINGS_REFERENCE.pt-BR.md](SETTINGS_REFERENCE.pt-BR.md) — Settings schema and compatibility rules.
- [TRACEABILITY.md](TRACEABILITY.md) & [TEST_PLAN.md](../TEST_PLAN.md) — Requirement-to-test traceability matrix.
- [RELEASE.md](RELEASE.md) & [BUILD_STATUS.md](../BUILD_STATUS.md) — Deterministic packaging and verification gates.

## Windhawk PR #8629 & Review History
- [PR_DESCRIPTION_TEMPLATE.md](PR_DESCRIPTION_TEMPLATE.md) — Full PR description (includes all 3 Before/After/Comparison images).
- [PR_REVIEW_RESPONSE.md](PR_REVIEW_RESPONSE.md) & [SUBMISSION_HANDOFF.md](SUBMISSION_HANDOFF.md) — Maintainer handoff and review responses.
- [AI_REVIEW_PR_8629.md](AI_REVIEW_PR_8629.md) — Consolidated AI review resolutions (Rounds 1–5).
- [SECOND_REVIEW_CLEANUP.md](SECOND_REVIEW_CLEANUP.md), [THIRD_REVIEW_RESOLUTION.md](THIRD_REVIEW_RESOLUTION.md), [FOURTH_REVIEW_RESOLUTION.md](FOURTH_REVIEW_RESOLUTION.md) — Round-by-round engineering resolutions.
- [CONTACT_TASK_VIEW_CUSTOMIZER.md](CONTACT_TASK_VIEW_CUSTOMIZER.md) — Optional outreach notes regarding Task View Customizer overlap.

## Evidence & Runtime Qualification
- `evidence/` — Real Windows 11 runtime logs, probe passes, and original unmodified screenshots (`TaskView_Before_original.webp`, `TaskView_After_original.webp`).
- `evidence/history/` — Historical `EVIDENCIAS_*.txt` qualification records across 3.0.x iterations.
