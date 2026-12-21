# Roadmap — Better Virtual Desktop Names (`task-view-desktop-name-fixes`)

Living roadmap tracking Windhawk catalog publication and future enhancements.

## Current Milestone: v3.0.11 — Windhawk Official Catalog Publication
- [x] Deterministic single-file builder (`build.py`) and zero-warning Windhawk Clang 20.1.3 compilation.
- [x] Per-name adaptive fitting engine with 6 built-in profiles and live text measurement.
- [x] Configurable rename input limit (`RenameMaxLength`, default 256, up to 4096 or unlimited `0`).
- [x] Smooth XAML-local `navigation.ScrollAnywhere` (ON by default), including left-button drag-to-scroll over previews, empty space, and desktop tiles.
- [x] Passed Windhawk `/ai-review` (0 blocking code issues, 0 side effects) and listed in Windhawk under verification (PR #8629).
- [x] Consolidated full source, tests, docs, CI, and evidence into `GabriielEger/better-virtual-desktop-names`.
- [ ] Final human reviewer sign-off and merge on `ramensoftware/windhawk-mods` PR #8629.

## Planned / Candidate Future Enhancements (v3.1.x+)
- **Maintainer Feedback Alignment**: Apply any final catalog/scope preferences requested by the Windhawk maintainer on PR #8629.
- **Windows 11 Build Tracking**: Keep symbol/XAML probing verified across upcoming Windows 11 25H2/26H1 shell updates with graceful fallback.
- **Scroll Feel Fine-Tuning**: Optional user-configurable scroll speed multiplier or momentum tuning if requested by users after public release.
- **Accessibility & High-DPI Refinements**: Expand multi-monitor mixed-DPI testing (100%/125%/150%/200%) for very long desktop names and tooltips.
- **ARM64 Evaluation**: Investigate native Windows 11 ARM64 Task View symbol/ABI compatibility if hardware testing becomes available.
