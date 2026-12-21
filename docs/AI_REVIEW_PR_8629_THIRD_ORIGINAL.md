### Submission review

*Note: This review was done by Claude. Due to the amount of submissions, doing a fully manual review for each pull request is no longer feasible. Thank you for understanding.*

Remember: The AI reviewer can be wrong - it may misread code, flag correct code as broken, or suggest changes that make things worse. Treat its findings as suggestions to verify, not instructions to follow blindly. You're responsible for the code you submit, so if a finding doesn't hold up, say so instead of changing working code to satisfy it.

Please address the following issues. The items in the collapsed sections are optional, so it's your call whether to address them.

---

Both fixes from the last round are in. The two unresolved optional hooks are gone, and unload no longer waits forever on a dead owner thread or a lost endpoint. However, the new fallback for those cases keeps the mod's DLL loaded, which needs a different approach. The overlap and image items are still waiting for the maintainer.

**1. The orphan fallback keeps a reference on the mod's own DLL.** `RetainImageForOrphan` (lines 3810–3818) calls `GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, …)` without `GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT`. That adds a reference to the mod's module, and nothing ever releases it. Windhawk unloads a mod with a single `FreeLibrary` right after `Wh_ModUninit`, and it expects that call to drop the last reference. With the extra reference:

- The image stays loaded in Explorer, along with its abandoned states and its window class: `UnregisterEndpoint` gives up at lines 3825–3828.
- Re-enabling the same build does nothing until Explorer restarts. `Wh_ModInit` sees `retainedImage` and returns `FALSE` (lines 4135–4138).
- An update loads as a second copy next to the stale one, because the `retainedImage` guard exists only in the old image.

It doesn't take the `PIN` flag to cause this; any reference that outlives `Wh_ModUninit` does. The fallback also fires in more cases than the orphan problem requires (`OwnerCleanup`, lines 1344–1353):

- Any dead owner whose `entries` or `pendingRoots` aren't empty triggers it, even if none of those records holds a delegate. For example, weak-only records left by a thread that merely called `get_Content` during a session.
- An unsolicited `WM_NCDESTROY` where `DetachOwner` succeeded (`Detached`) triggers it too, although everything on that thread was already revoked and restored.
- So does a live owner without a usable endpoint (the last line of `OwnerCleanup`).

Suggested replacement, so that no case needs the image kept:

- **Dead owner:** nothing can run on that thread anymore.
  - Keep its records allocated, as `abandoned` already does, so that no XAML reference is released off-thread. Log `DeadOwnerWitnesses`, then continue the unload.
  - If the witness count is 0, no XAML object references the mod's code, and unloading is safe.
  - If it isn't 0, the delegates belong to objects on a thread that no longer exists. The remaining risk is that code on another thread releases one of those objects later. Windhawk requires the module to be unloadable after `Wh_ModUninit`, so that's the trade-off to accept, and the log line records it.
- **`Detached`:** `DetachOwner` already succeeded on the owner thread. Its `Detach` calls only succeed once the witnesses are gone, so every delegate has been revoked. Treat this case as done. If you want proof that the `WM_NCDESTROY` handler has returned, make one synchronous no-op call into that thread with the [`RunFromWindowThread`](https://github.com/ramensoftware/windhawk-mods/blob/1a8361d1e61301c79853e0388137e063e767727f/mods/taskbar-labels.wh.cpp#L328) pattern, on another window of that thread. That call runs only after the handler has returned.
- **`Lost`, or a live owner without an endpoint:** the thread is alive and still has handlers registered. Have `CleanupOwners` run `DetachOwner` on it through `RunFromWindowThread` on another window of that thread, instead of keeping the image. Task View Customizer reaches its Task View threads the same way in [`Wh_ModBeforeUninit`](https://github.com/ramensoftware/windhawk-mods/blob/1a8361d1e61301c79853e0388137e063e767727f/mods/task-view-customizer.wh.cpp#L2846-L2857). Blocking on a live thread is fine, as discussed last round.

Then `RetainImageForOrphan`, `retainedImage`, the check in `Wh_ModInit` and the README notes at lines 87–88 and 159–160 can all be removed.

**2. Overlap with existing mods (maintainer's call, unchanged).** The PR body and the README "Related mods" note (lines 75–79) explain how the mod differs from Task View Customizer, Taskbar Styler and CoverTabby ([option 1](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods#option-1-explain-why-it-should-be-a-separate-mod)). You're open to merging the feature into Task View Customizer, but its author hasn't been contacted ([option 2](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods#option-2-offer-your-contribution-to-the-existing-mods-author)). Whether that's enough is up to the maintainer; see [Overlap with existing mods](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods).

**3. README image (maintainer's call, unchanged).** The image is labeled as an AI-assisted illustration rather than an unmodified screenshot (line 30), and you've asked to keep it. My recommendation is still a real before/after capture, with the illustration as an optional second image. The maintainer decides.

Optional improvements



Minor polish — none of this affects users, so it's your call.

- **ARM64 wording in the README** (lines 47 and 117): with `@architecture x86-64`, Windhawk runs the mod natively in Explorer on ARM64 devices. "Native ARM64 is not supported" therefore tells ARM64 users that the mod won't run, when it will. "Untested on ARM64" is accurate.
- **Unused and test-harness code** (still present; you deferred it):
  - Code that is never used:
    - `RootSchedule` (lines 1221–1244)
    - `DiscoveryRetry` (lines 1185–1200) and the `Entry::discoveryRetry` member (line 2098)
    - the write-only fields `sessionSeen` (lines 2846 and 3163) and `lastSession` (lines 2095 and 2944)
    - the accessors `HasPostedWork`, `Calls`, `WrongThread`, `FailedPosts` and `Removal` (lines 817–826), and `ElementEvents::State()` (line 435)
  - Test-host comments: lines 638–640, 720–721, 817 and 2638.
  - The `assert`s at lines 423, 428, 722, 2748 and 2798. If assertions are compiled in, a failing one aborts Explorer.
- **String settings** (lines 1382–1389 and 1420–1433): `Wh_GetStringSetting` never returns `NULL`, and `WindhawkUtils::StringSetting::make(key)` frees the string for you.
- **Typed hooks:** the `Wh_SetFunctionHook` calls with `void*` casts (lines 3651–3658 and 4023) can use `WindhawkUtils::SetFunctionHook`, which checks the hook's signature at compile time.
- **Log prefix:** Windhawk already prefixes every log line with the mod name, so `TVPRO` is redundant.
- **Build-script leftovers:**
  - Repeated include blocks: lines 375–380, 491–492, 558–560, 589–604, 834–836, 957–959, 1039, 1099–1102 and 1303.
  - The "Inlined by build.py" comment (line 831).
  - The `tv3` prefix on every setting key.



Functionality notes



Non-critical observations and ideas about the feature behavior itself.

- **Root `LayoutUpdated` (unchanged; you deferred it):** the handler on the Task View root (lines 2713–2714) re-walks the desktop bar (lines 3510–3523) up to once every 16 ms while anything in Task View lays out. `ContainerContentChanging` on the `DesktopsList` `ListView` is a narrower signal for new desktop cards; Task View Customizer [uses it](https://github.com/ramensoftware/windhawk-mods/blob/1a8361d1e61301c79853e0388137e063e767727f/mods/task-view-customizer.wh.cpp#L2375).



Code overview



For the maintainer: a map of the mod and what it touches outside its own process. Descriptive only — anything that needs a change is listed above. Line numbers refer to the mod source at commit `f37d76f`. This mod is new, so everything below is new.

**Code regions**

- Line 1–15: metadata. Targets `explorer.exe` with `x86-64`, and links `runtimeobject`, `ole32` and `oleaut32`.
- Line 17–164: README in English and Brazilian Portuguese, with a labeled AI-assisted comparison image, a "Related mods" note, and a note about resources kept until Explorer restarts.
- Line 166–339: settings: a profile dropdown, a preset-override switch, and the `tv3General`, `tv3Text` and `tv3Editor` groups. The Windhawk 2.0 annotations are written behind `#!` markers.
- Line 341–828: includes and event plumbing:
  - the `ElementEvents` token ledger
  - the `DeferredEvents` coalescer
  - `CallbackWitness`, which tracks whether each delegate is still alive
  - `NativeElementEvents`, which registers `Loaded`, `SizeChanged`, `Unloaded` and a text notification on a target and revokes them through the raw ABI, with a delivery-stopped fence
- Line 830–1356: pure helpers:
  - the fitting search, profiles, slot budget and rename policy
  - bootstrap and restore policy, and `WorkGate`
  - the decimal parser, root budgets and retry state
  - `OwnerCleanup` (lines 1340–1353), the unload decision for each owner thread: done, send cleanup, dispose of an empty dead owner, or keep the image
- Line 1359–1444: `Config` / `ReadConfig`.
- Line 1447–2025: `FindGrid` / `GetGeometry`, `NativeMeasure`, `Ownership` (conditional property writes and restore), `WeakTarget` and `RenameLimit` (raises the rename `TextBox`'s `MaxLength`).
- Line 2028–2635: `FitCache` and `Entry::Update`, which fits, writes the properties, verifies the result, syncs the tooltip and restores per element.
- Line 2638–2878: globals and `Guard`, and the watches and per-thread state:
  - `RootSignal` / `RootWatch`: `LayoutUpdated`, `Loaded` and `Unloaded` on proven Task View roots
  - `EditorSignal` / `EditorWatch`: composition and focus events on the rename box
  - `Tracked`, `PendingRoot` and `Registry`
  - `ThreadState`, with the delivery-stopped, endpoint-end, quarantined and abandoned markers
- Line 2879–3237:
  - `EnsureThread`, which creates a message-only endpoint window per thread
  - `AttachTarget` / `Track`, `Invalidate` and `EarlyTarget`
  - `Tick`
  - `DeadOwnerWitnesses`
  - `Walk`
- Line 3240–3541: root discovery: anchor detection, `FindAnchor`, `PrimeProvedWatch`, `QueueRoot`, `InspectRoot`, `TryCurrentWindow` and `ScanRoots`.
- Line 3542–3666: content hook functions and `InstallXaml`, with the `SYMBOL_HOOK` array for `Windows.UI.Xaml.dll` (five XAML island/root `get_Content` / `put_Content` symbols).
- Line 3669–3919: endpoint machinery:
  - `RunOwnerWork` and `DetachOwner`
  - `EndpointProc`: update and retry-timer messages, `kCleanup`, and handling of an unsolicited `WM_NCDESTROY`
  - class registration, plus `RetainImageForOrphan` (lines 3810–3818)
  - `BeforeShow` / `AfterShow` / `WakeOwners`
  - `CleanupOwners` (lines 3873–3919)
- Line 3922–4028: hooks on `TaskViewHost::Show`, `XamlGamingTaskViewHost::Show` and `VirtualDesktopSwitcherHost::Show`, and `InstallHost` with the `SYMBOL_HOOK` array for `twinui.pcshell.dll`.
- Line 4029–4131: the `Bootstrap` worker, which polls for the shell window and both modules, resolves the symbols and applies the hooks; and `ReleaseBootstrap`.
- Line 4133–4240: Windhawk callbacks:
  - `Wh_ModInit` refuses to start while an image reference is retained, skips non-shell Explorer processes, and registers the endpoint class.
  - `Wh_ModAfterInit` starts the worker.
  - `Wh_ModSettingsChanged` publishes the new config and wakes the owner threads.
  - `Wh_ModBeforeUninit` joins the worker, closes `WorkGate`, runs `CleanupOwners` and unregisters the endpoint class.
  - `Wh_ModUninit` frees the per-thread states except the abandoned ones, and releases the module references.
- Line 4243–4298: `static_assert`s that every global and thread-local variable is trivially destructible.

**Side effects of interest**

- None found. The mod only hooks functions inside `explorer.exe` and changes properties of the Task View desktop-name XAML elements. Its window messages go only to its own message-only windows on Explorer's threads (lines 2900–2901, 3861–3868 and 3911). Its only cross-process read is the owner PID of `GetShellWindow()` (lines 4032–4036).



---

**Next steps:**

- `/ai-review` - after pushing fixes, to get a review of the updated code. You can repeat this as many times as you need, but each review is thorough and usually there's no need for more than 2-3 iterations.
- `/ready-for-reviewer` - once you're satisfied with the state of the pull request, to hand it over to a human reviewer. If some findings above are left unaddressed, add a short note explaining why.

See the [review process](https://github.com/ramensoftware/windhawk/wiki/Mod-submission-review-process) for details.

Important: Each reply that was generated by AI must be disclosed by including the following text in the reply: "Generated by AI. Model: (ai-model-name)".