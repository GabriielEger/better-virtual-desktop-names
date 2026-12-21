## Overview

Better Virtual Desktop Names improves native Windows 11 Task View names using available width, adaptive fitting, six profiles, conditional tooltips, longer rename input (256 UTF-16 code units by default), and smooth desktop-row scrolling from anywhere in Task View (`navigation.ScrollAnywhere`, ON by default)—including over window previews, empty background, and while dragging a window thumbnail to another desktop. Windows controls name persistence. Alt+Tab and native desktop switching remain unchanged.

## Overlap

Task View Customizer focuses on broader desktop-list appearance and switching behavior. This mod focuses on per-name measurement, adaptive layout, input limits, and XAML-local smooth desktop strip wheel scrolling. Taskbar Styler supports static styles and MaxLength rules, not the full adaptive strategy and conditional tooltip; CoverTabby provides an alternative switcher. Avoid competing rules on the same elements. I am open to contributing the feature to Task View Customizer; no author response is confirmed. Separate distribution versus integration remains the maintainer's decision.

## Latest review changes & SCROLL-01 feature

- **Smooth Task View anywhere wheel scrolling (`navigation.ScrollAnywhere`, default `true`):**
  - Uses XAML-local `UIElement::PointerWheelChanged` on the discovered Task View root (`handledEventsToo = false`), with **zero** global mouse hooks (`WH_MOUSE_LL`), **zero** synthetic input (`SendInput`), and **zero** extra polling timers.
  - Uses `ScrollViewer::ChangeView(..., disableAnimation = false)` with native Windows step sizing (`ComputePixelsPerNotch` from `ViewportWidth` and `SPI_GETWHEELSCROLLLINES`), animation-envelope burst reconciliation (`450 ms`), immediate mid-flight reversal, and `Handled = true` only when `ChangeView` accepts the move.
  - Allows smooth scrolling while dragging a window thumbnail with the left mouse button (including over the desktop tiles strip where native `ScrollViewer` leaves wheel input unhandled), while strictly excluding text editors/IME composition, popups/flyouts/menus, sliders/scrollbars, vertically scrollable nested containers, modifier keys, right/middle/X buttons, horizontal tilt wheel, touch/pen, RTL strips, and normal non-drag native strip scrolling.
  - Uses STA-owned `CallbackWitness<1>`, canonical `XamlRoot` deduplication, checked raw ABI `IUIElement::remove_PointerWheelChanged`, separated trace budgets (`scrollTraces` / `scrollMoveTraces`), and full `DeadOwnerWitnesses` integration.
  - Can be disabled at any time under **Navigation** with immediate revocation.
- **R4 review polish preserved:**
  - Bounded exceptional dead-owner/live-witness wait to 1 second per signaled owner, with a final witness observation before abandonment (never destroying apartment-bound records off-thread). Residual late-delegate risk is explicitly disclosed for human maintainer review.
  - Consolidated system/WinRT includes at the top of the generated single file and removed redundant modular include guards.
  - All 27 existing settings keys, defaults, and six profiles remain intact and independent of `navigation.ScrollAnywhere`.

## Validation

Candidate SHA-256: `33a6b3798084679b855c2e077f47aee801aa0b1b1e3cf56457bcddbf5eb71056`.
- **Official Windhawk Clang 20.1.3 compile (`SCROLL-X01`):** PASS (`x86_64-w64-windows-gnu`, `-std=c++23 -O2 -Wall -Wextra`, 0 errors, 0 warnings).
- **Portable regression (`SCROLL-P01..P14`):** C++23 test suite (5,000 seeded random property cases for `ScrollPolicy`, `ComputePixelsPerNotch`, 21-reason routing decision table, smooth-animation burst reconciliation, lifecycle/witness/failure-injection mocks, static process-shutdown audit) and the full Python `unittest` suite PASS.
- **Live Windows 11 Explorer runtime:** Verified multi-monitor (3 monitors, 23 virtual desktops) smooth scrolling, window-drag scrolling over previews/empty space/desktop tiles, and 4 full mod disable/enable unload cycles (`updateErrors=0`, `uncleanedThreadStates=0`, `abandonedThreadStates=0`).
- **Isolated native probe predecessor:** All 10 probe inputs remain byte-identical to the passed Windows 11 build 26300 AMD64 / SDK 26100 run (`N01–N10`, `RUN_PASS`). ARM64 is untested.

## Visual comparison

![Real Task View before / Antes](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/TaskView_Before_original.webp)

![Real Task View after / Depois](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/TaskView_After_original.webp)

![Before and after / Antes e depois — illustrative comparison](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png)

Illustrative comparison based on screenshots, with AI-assisted visual presentation; not an unmodified screenshot.

## Project information

Version 3.0.11; `task-view-desktop-name-fixes`; Gabriel Eger; GPL-3.0-only; `explorer.exe`; `x86-64`. I take responsibility for the submitted code and review.

<!-- ⚠️ Please keep the template below intact and fill in the relevant sections. Any additional content can be placed above the template. -->

## Changelog

If this pull request updates an existing mod, describe the changes inside the changelog markers. Don't include the version number:

<!-- changelog:start -->

<!-- changelog:end -->

## Mod authorship

If this pull request introduces a new mod, please complete the section below.

This mod was created by:

- [ ] The submitter, without AI assistance
- [x] The submitter, with AI assistance
- [ ] Claude
- [x] ChatGPT
- [x] Gemini
- [ ] Another AI (please specify):
- [ ] Other (please specify):

Please select the options that best apply. Your selection does not affect the acceptance criteria, but it helps reviewers understand the context of the code and provide relevant feedback.
