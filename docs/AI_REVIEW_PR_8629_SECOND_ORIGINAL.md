### Submission review

*Note: This review was done by Claude. Due to the amount of submissions, doing a fully manual review for each pull request is no longer feasible. Thank you for understanding.*

Remember: The AI reviewer can be wrong - it may misread code, flag correct code as broken, or suggest changes that make things worse. Treat its findings as suggestions to verify, not instructions to follow blindly. You're responsible for the code you submit, so if a finding doesn't hold up, say so instead of changing working code to satisfy it.

Please address the following issues. The items in the collapsed sections are optional, so it's your call whether to address them.

---

Good progress. These are now done:

- The global message-loop and loader hooks, the five generic name/text hooks and the calibration are gone.
- The targets are driven by their own XAML events.
- `@architecture` is `x86-64`, and the README notes that ARM64 is untested.
- The PR lists a tested build.

Four items remain. Two of them are decisions for the maintainer.

**1. Unload can wait forever on a thread that no longer runs.** `CleanupOwners` (lines 3888–3916) loops until every owner state is `cleaned`. Two states can never get there:

- **An owner thread that exited with handlers attached.** For a dead thread, the loop stops only when `mayHaveDelegates` is false (`CanDisposeDeadOwner`, lines 1330–1333). That flag is cleared only on the owner thread itself: in `RefreshDelegateFlag` (called at line 3739) and in `DetachOwner` (line 3765). Once the thread has exited, nothing can clear it. The loop then sleeps 50 ms and retries forever, even if XAML released every delegate when that thread's tree was torn down.
- **An endpoint window that was destroyed while its thread is still alive.** The `WM_NCDESTROY` handler (lines 3821–3831) runs `DetachOwner` and clears `endpoint`, but it doesn't set `cleaned`. The loop then has no window to send `kCleanup` to, and the thread is still alive, so it never ends.

While `Wh_ModBeforeUninit` is stuck, Windhawk's engine thread in Explorer is blocked. The mod can't be disabled or updated until Explorer restarts. Suggested fix:

- In `WM_NCDESTROY`, set `cleaned` when `DetachOwner` succeeds, as the `kCleanup` path does.
- For a dead owner, decide from the delegates themselves. Once the owner thread is gone, the engine thread can safely check the `CallbackWitness` entries in that state's `NativeElementEvents`, `RootWatch` and `EditorWatch` objects.
  - If they have all expired, dispose of the state.
  - If not, log it and leave the state allocated. Don't delete it in `Wh_ModUninit`, so that its XAML references aren't released off-thread. Task View Customizer does this for an unavailable UI thread in its [`Wh_ModBeforeUninit`](https://github.com/ramensoftware/windhawk-mods/blob/09d7ec67b6978d409913fd58d201d57e3a60d956/mods/task-view-customizer.wh.cpp#L2858-L2862).

The other waits you mentioned are fine. Blocking in `SendMessageW` while a live owner thread is busy is the usual pattern. The worker also has to be joined even when symbol download is slow (the \~74 s you saw), because `HookSymbols` can't be cancelled.

**2. Remove the two optional hooks that never resolved.** Your log shows `FrameworkElement.forward.add_Loaded` and `Source.put_Content` as unavailable, so that code has never run on any build. The `add_Loaded` candidate (lines 3656–3659) also brings back a hook on a generic XAML function: `ctl::interface_forwarder<IFrameworkElement, …>::add_Loaded` runs for every `Loaded` registration in Explorer. On a build where it resolves, `NativeLoadedAddHook` (lines 3558–3586) would run untested code inside each of those calls:

- a `VirtualQuery` call
- a read of vtable slot 43
- `QueueRoot`, which can create a window and register event handlers from inside another component's event registration

Discovery already works through the content hooks and the `Show` hooks. Please remove both candidates, together with `ReadPointerSlot` / `NativeLoadedInterface` (lines 3530–3554) and the `LoadedAdd` branch in `InstallXaml` (lines 3700–3706). If a future build turns out to need one of them, it can come back once it has been tested there.

**3. Overlap with existing mods (maintainer's call).** Following [Overlap with existing mods](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods), the PR body now explains how the mod differs from Task View Customizer, Taskbar Styler and CoverTabby ([option 1](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods#option-1-explain-why-it-should-be-a-separate-mod)), and the README has a matching "Related mods" note (lines 75–79). You also say you're open to integrating the feature into Task View Customizer. Its author hasn't been contacted ([option 2](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods#option-2-offer-your-contribution-to-the-existing-mods-author)). The maintainer decides whether the explanation is enough.

**4. README image (maintainer's call).** The README now labels the image as an AI-assisted illustration rather than an unmodified screenshot (line 30), and you asked whether that's acceptable. My recommendation is the same as before: users decide based on the screenshot, so a real before/after capture of Task View shows them what they'll actually get. You could keep the illustration as a second image below it. The maintainer will make the final call.

Optional improvements



Minor polish — none of this affects users, so it's your call.

- **Unused and test-harness code:** removing these would make the file noticeably smaller for the human reviewer.
  - Unused code:
    - `RootSchedule` (lines 1211–1234) is never used.
    - `DiscoveryRetry` (lines 1175–1190) is used only by the unused `Entry::discoveryRetry` member (line 2078).
    - `sessionSeen` and `lastSession` are written (lines 3138 and 2919) but never read.
    - The "qualification" accessors of `NativeElementEvents` (lines 807–816) are never called. The same goes for the counters only they read (`calls`, `wrongThread`, `failedPosts`, `removal_`) and for `ElementEvents::State()` (line 431).
  - Test-harness comments: several comments refer to a test host or a "candidate" (lines 618, 634–636, 710–711, 807 and 3884–3887).
  - Assertions: the `assert`s in constructors and destructors (lines 419, 424, 712, 2726 and 2775) are diagnostics from your test host. If assertions are compiled in, a failing one aborts Explorer, so a `Wh_Log` line is safer.
- **String settings** (lines 1362–1369 and 1400–1413, unchanged): `Wh_GetStringSetting` never returns `NULL`, so the `if (!raw)` / `if (profile)` checks never trigger. `WindhawkUtils::StringSetting::make(key)` also frees the string for you.
- **Typed hooks:** the `Wh_SetFunctionHook` calls with `void*` casts (lines 3691–3703 and 4020) can use `WindhawkUtils::SetFunctionHook`, which checks the hook's signature at compile time. `HookSymbols` can also install the hooks directly from the `SYMBOL_HOOK` entries. It already returns addresses inside the module, so the separate `ExecutableInModule` / alias pass isn't needed.
- **Log prefix:** Windhawk already prefixes every log line with the mod name, so the `TVPRO` prefix is redundant.
- **Build-script leftovers:** the inlined blocks repeat their includes (lines 371–376, 487–488, 554–556, 824–826, 947–949, 1029, 1089–1092 and 1293). Lines 585–600 even repeat the `NOMINMAX` guard, `<windows.h>` and the C++/WinRT headers. The file also still has the `TV3_*_HPP` guards, the "Inlined by build.py" comment (line 821) and the `tv3` prefix on every setting key.



Functionality notes



Non-critical observations and ideas about the feature behavior itself.

- **Root `LayoutUpdated` re-walks the desktop bar on every layout pass.** `LayoutUpdated` is raised after each layout pass anywhere in that XAML tree, including the window-preview animations and hover effects. The mod's handler (lines 2691–2692) posts a message and re-walks the desktop bar (lines 3481–3497) up to once every 16 ms, so the walk can run about once per frame while Task View animates. The per-element events already cover changes to known cards. For new desktop cards, `ContainerContentChanging` on the `DesktopsList` `ListView` is a narrower signal; Task View Customizer [uses it](https://github.com/ramensoftware/windhawk-mods/blob/09d7ec67b6978d409913fd58d201d57e3a60d956/mods/task-view-customizer.wh.cpp#L2375). The root handler could then be dropped once the bar has been found.
- **Testing coverage:** only one build was tested (26300.10251 with Windhawk 2.0 beta). Other Windows 11 builds and Windhawk 1.7.3 rely on the same symbol names, and the mod stays inactive if they don't resolve. A quick check on one more build would still be worthwhile, if you have access to one.



Code overview



For the maintainer: a map of the mod and what it touches outside its own process. Descriptive only — anything that needs a change is listed above. Line numbers refer to the mod source at commit `113a6a7`. This mod is new, so everything below is new.

**Code regions**

- Line 1–15: metadata. Targets `explorer.exe`, `x86-64`, and links `runtimeobject`, `ole32` and `oleaut32`.
- Line 17–160: README in English and Brazilian Portuguese, with a labeled AI-assisted comparison image and a "Related mods" note.
- Line 162–335: settings. A profile dropdown and a preset-override switch, then the `tv3General` (layout), `tv3Text` (font, wrapping, tooltip) and `tv3Editor` (rename field) groups. Windhawk 2.0 annotations are written behind `#!` markers.
- Line 337–818: includes and event plumbing:
  - the `ElementEvents` token ledger
  - the `DeferredEvents` coalescer
  - `CallbackWitness`, a weak lifetime witness for each delegate
  - `NativeElementEvents`, which registers `Loaded`, `SizeChanged`, `Unloaded` and a text notification on a target (a property callback for the `TextBlock`, `TextChanged` for the `TextBox`) and revokes them through the raw ABI
- Line 820–1335: pure helpers: the font-fitting search, profile presets, the slot budget, the rename-limit policy, the bootstrap and restore policy, `WorkGate`, the decimal parser, root search budgets and retry state machines.
- Line 1338–1424: `Config` / `ReadConfig`. Reads every setting and applies the profile preset.
- Line 1427–2005:
  - `FindGrid` / `GetGeometry`: available width and height in a `VirtualDesktopElementThemed` card
  - `NativeMeasure`: detached `TextBlock` measurement
  - `Ownership`: conditional property writes and restore
  - `WeakTarget`
  - `RenameLimit`: raises the rename `TextBox`'s `MaxLength`
- Line 2008–2615: `FitCache` and `Entry::Update`. Per element: fit, property writes, readback verification, tooltip sync and restore.
- Line 2618–2836: globals and `Guard`, plus the watches and per-thread state:
  - `RootSignal` / `RootWatch`: `LayoutUpdated`, `Loaded` and `Unloaded` on proven Task View roots
  - `EditorSignal` / `EditorWatch`: `TextCompositionStarted`, `TextCompositionEnded` and `LostFocus` on the rename box
  - `Tracked`, `PendingRoot`, `ThreadState` and `Registry`
- Line 2837–3207:
  - `EnsureThread`, which creates a per-thread message-only endpoint window
  - `AttachTarget` / `Track`
  - `Invalidate`
  - `EarlyTarget`, which fits inside an element's own event
  - `Tick`, the per-thread fit loop
  - `Walk`
- Line 3209–3514: root discovery:
  - anchor detection (`TaskViewTimeline`, `VirtualDesktopBar`, `VirtualDesktopElementThemed`)
  - `FindAnchor`, a budgeted breadth-first search
  - `PrimeProvedWatch`, `QueueRoot`, `InspectRoot`, `TryCurrentWindow` and `ScanRoots`
- Line 3515–3712: hook functions and `InstallXaml`, with the `SYMBOL_HOOK` array for `Windows.UI.Xaml.dll`. It covers XAML island and root `get_Content` / `put_Content`, plus an optional `add_Loaded` forwarder that checks a vtable slot and the caller module.
- Line 3715–3916: endpoint machinery:
  - `RunOwnerWork`
  - `DetachOwner`
  - `EndpointProc`, which handles update, retry-timer and cleanup messages
  - window class registration and unregistration
  - `BeforeShow` / `AfterShow` / `WakeOwners`
  - `CleanupOwners`, which runs a synchronous `SendMessageW` cleanup on each owner thread
- Line 3919–4025: hooks on `TaskViewHost::Show`, `XamlGamingTaskViewHost::Show` and `VirtualDesktopSwitcherHost::Show`, and `InstallHost` with the `SYMBOL_HOOK` array for `twinui.pcshell.dll`.
- Line 4026–4128: the `Bootstrap` worker. It polls for the shell window and both modules (125 ms backoff, capped at 1 s), takes module references, resolves the symbols and calls `Wh_ApplyHookOperations`. Also `ReleaseBootstrap`.
- Line 4130–4232: Windhawk callbacks:
  - `Wh_ModInit` skips non-shell Explorer processes and registers the endpoint class.
  - `Wh_ModAfterInit` starts the worker.
  - `Wh_ModSettingsChanged` publishes the new config and wakes the owner threads.
  - `Wh_ModBeforeUninit` joins the worker, closes `WorkGate`, cleans up each owner thread and unregisters the class.
  - `Wh_ModUninit` frees the per-thread states and the module references.
- Line 4235–4292: `static_assert`s that every global and thread-local variable is trivially destructible.

**Side effects of interest**

- None found. The mod only hooks functions inside `explorer.exe` and changes properties of the Task View desktop-name XAML elements. Its window messages go only to its own message-only windows on Explorer's threads (lines 2873–2874, 3877–3882 and 3907). Its only cross-process read is the owner PID of `GetShellWindow()` (lines 4029–4033).


