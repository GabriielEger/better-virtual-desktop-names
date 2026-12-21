### Submission review

*Note: This review was done by Claude. Due to the amount of submissions, doing a fully manual review for each pull request is no longer feasible. Thank you for understanding.*

Remember: The AI reviewer can be wrong - it may misread code, flag correct code as broken, or suggest changes that make things worse. Treat its findings as suggestions to verify, not instructions to follow blindly. You're responsible for the code you submit, so if a finding doesn't hold up, say so instead of changing working code to satisfy it.

Please address the following issues. The items in the collapsed sections are optional, so it's your call whether to address them.

---

The fitting logic itself is careful, but the mod needs runtime testing and a much lighter integration with Explorer before human review. There are also a few catalog items.

**1. Test on Windows and report the results in the PR.** The PR body says "Windows runtime validation ... pending". Much of this mod can only be checked by running it. It resolves 13 internal symbols in two modules (lines 2803–2863 and 2999–3017), and a runtime calibration step (lines 2518–2561) decides whether five of those hooks do anything at all (see item 2). Please run the mod on the Windows 11 builds you target, list those builds in the PR, and cover these cases:

- the mod enabled while Explorer is running, and the mod active when Explorer starts (after a restart of Explorer or a sign-in)
- a settings change while Task View is open
- disabling the mod while Task View is open and while a rename is in progress

Please also attach the `TVPRO` log lines from one session. Say in particular whether `TVPRO ABI verified` ever appears.

**2. The way the mod hooks into Explorer is much heavier than this feature needs.** To adjust two named elements on the Task View desktop cards, the mod does the following:

- **Message-loop hooks:** it hooks `DispatchMessageW` and `PeekMessageW` for every thread in Explorer (lines 3130–3152), and runs its XAML work from inside them. `Tick` measures text and writes XAML properties. `PeekMessageW` is also called from nested and modal message loops, such as COM's wait for an outgoing call. So XAML writes can happen in the middle of whatever Explorer or XAML was doing on that thread, which is an unsafe point for them.
- **Hooks on common XAML functions:** it hooks generic XAML functions that run for every XAML element in Explorer: `FrameworkElement::get_Name`/`put_Name`, `TextBlock::get_Text`/`put_Text` and `TextBox::put_Text` (lines 2837–2862). That includes the taskbar, the tray, Alt+Tab and Snap layouts.
- **Calibration that probably never succeeds:** those five hooks act only after `Calibrate()` confirms that the hook's `this` equals the public interface pointer of the object (lines 2689–2701 and 2728–2739). To check this, `Calibrate()` creates a detached `TextBlock` and `TextBox` from inside a hooked `get_Name`/`put_Name`/`get_Content` call. But these are `DirectUI::*Generated` implementation methods, and their `this` normally points to the implementation object, not to the interface. If that holds here, calibration never succeeds. The five hooks then only add overhead, plus the creation of two XAML controls inside an arbitrary XAML call.
- **Heuristics and self-protection code:** there are many timing windows (40, 100, 250, 300, 1500, 1800 and 8000 ms), retry counters, and safeguards such as `WorkGate`, vtable matching, `ExecutableInModule`, and the resolve-then-hook alias checks. This is why the file is 3,400 lines, and it is the part a maintainer would have to review and keep working after each Windows update.

The same feature can be driven by XAML events:

1. Keep the `TaskViewHost::Show` / `VirtualDesktopSwitcherHost::Show` hooks and the `get_Content` root hooks for discovery. Walk the tree to `VirtualDesktopNameBlock` / `VirtualDesktopCustomNameBlock` on the UI thread, as `InspectRoot` already does.
2. Subscribe to the elements' own events: `SizeChanged`, `Loaded`, `RegisterPropertyChangedCallback(TextBlock::TextProperty)`, and `TextBox::TextChanged` for the rename field.
3. On a settings change and in `Wh_ModBeforeUninit`, restore the properties and revoke the handlers on each element's UI thread. Use the [`RunFromWindowThread`](https://github.com/ramensoftware/windhawk-mods/blob/bff281f60053e7e24c90fe72825037066ab238e4/mods/taskbar-labels.wh.cpp#L328) pattern for this. Task View Customizer does the same for these Task View threads: it revokes its handlers in [`Detach`](https://github.com/ramensoftware/windhawk-mods/blob/bff281f60053e7e24c90fe72825037066ab238e4/mods/task-view-customizer.wh.cpp#L1848), and runs that on each UI thread from [`Wh_ModBeforeUninit`](https://github.com/ramensoftware/windhawk-mods/blob/bff281f60053e7e24c90fe72825037066ab238e4/mods/task-view-customizer.wh.cpp#L2712).

The comment at line 3035 says "No callback registered with a XAML event or timer can survive mod unload". That requirement still holds with handlers, as long as they are revoked on their UI thread before `Wh_ModBeforeUninit` returns. This design removes the message-loop hooks, the five name/text hooks, the calibration, `WorkGate` and the polling `Tick`. The fitting code (`tv3fit::Choose`, `NativeMeasure`, `Ownership`, `GetGeometry`) can stay mostly as it is.

**3. Overlap with existing mods.** Per [Overlap with existing mods](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods), here is how this mod compares with the closest ones:

- **Task View Customizer** (`task-view-customizer`, merged) customizes the same Task View desktop list: its layout, background materials, highlights, the New desktop button and hover switching. It doesn't touch the desktop-name `TextBlock`/`TextBox`. Name fitting would fit naturally there as an extra option. The PR doesn't mention this mod.
- **Windows 11 Taskbar Styler** can already set static properties on `TextBlock#VirtualDesktopNameBlock`; its bundled themes set `FontSize`/`Margin` there (e.g. [line 2112](https://github.com/ramensoftware/windhawk-mods/blob/bff281f60053e7e24c90fe72825037066ab238e4/mods/windows-11-taskbar-styler.wh.cpp#L2112)). Rules can therefore reproduce the "Wrap at normal size" and "Width only" profiles, and the longer `MaxLength` on `TextBox#VirtualDesktopCustomNameBlock`. They can't reproduce the per-name adaptive font size or the tooltip that appears only when a name is cut off.
- **CoverTabby** replaces the switcher UI, so it's a different concept.

What you did: the PR body explains the difference from Taskbar Styler and CoverTabby ([option 1](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods#option-1-explain-why-it-should-be-a-separate-mod)). It doesn't cover Task View Customizer, and no author was contacted. The README names the two mods only as compatibility notes; the wiki also asks for a short note on how the mod differs. Possible paths: offer the name fitting to Task View Customizer's author ([option 2](https://github.com/ramensoftware/windhawk-mods/wiki/Overlap-with-existing-mods#option-2-offer-your-contribution-to-the-existing-mods-author)), or explain why it should stay a separate mod. Whether that's enough is the maintainer's call.

**4. Replace the README image with an unmodified screenshot.** The image at line 21 is captioned (line 23) as an "illustrative comparison ... with AI-assisted visual styling". Users judge a visual mod by its screenshot, so the image should show exactly what the mod renders. The PR body says unmodified screenshots are still pending. Please replace the image and its caption once you have them; a real before/after pair of Task View captures works well. The `raw.githubusercontent.com` host is fine.

**5. Use `@architecture x86-64` instead of `amd64`.** `amd64` keeps the mod off ARM64 devices entirely, yet nothing in it is x64-specific:

- there are no byte patterns or assembly
- the hook prototypes are the same on ARM64
- the symbol names are the same on ARM64

If a symbol doesn't resolve on some build, `Bootstrap` already leaves the mod inactive (lines 3186–3199). `x86-64` is the usual choice for Windows 11 Explorer mods, and on ARM64 it runs natively in Explorer. If ARM64 is untested, say so in the README instead of excluding those users. The comment at line 2938 ("The ABI is x64") can go too.

Optional improvements



Minor polish — none of this affects users, so it's your call.

- **String settings** (lines 784–791 and 822–835): `Wh_GetStringSetting` never returns `NULL`, so the `if (!raw)` / `if (profile)` checks never trigger. `WindhawkUtils::StringSetting` also removes the manual free:
  ```
  static double Decimal(PCWSTR key, double fallback, double low, double high) {
      return tv3refine::Decimal(WindhawkUtils::StringSetting::make(key),
                                fallback, low, high);
  }
  ```
- **Typed hooks:** `DispatchMessageW`, `PeekMessageW`, `LoadLibraryExW` and the three `Show` hooks (lines 3029–3030 and 3138–3149) use raw `Wh_SetFunctionHook` with `void*` casts. `WindhawkUtils::SetFunctionHook` checks the hook's signature at compile time. Also, if you keep `HookSymbols`, you can pass the hook and original pointers in the `SYMBOL_HOOK` entries directly. `HookSymbols` already returns addresses inside the module, so the separate address pass with `ExecutableInModule` isn't needed.
- **Log prefix:** Windhawk already prefixes every log line with the mod name, so the `TVPRO` prefix is redundant.
- **Build-script leftovers:** the `TV3_*_HPP` include guards, the "Inlined by build.py" comment (line 358), and the repeated `#include`s inside the inlined blocks (lines 361–363, 484–486, 566 and 622–625) all come from your build script. Users read and edit this file in Windhawk, so it should read as source. The same goes for the `tv3` prefix on every setting key: for a new mod, plain keys are easier to read in the YAML settings mode.
- **README upgrade note:** the "Updating from an older local version?" notes (lines 78–79 and 142–143) refer to builds that were never in the catalog, so they can be removed.



Functionality notes



Non-critical observations and ideas about the feature behavior itself.

- **Tree walks on unrelated XAML roots:** for 8 seconds after Task View opens, any `get_Content` call on any XAML island in Explorer starts a tree walk (lines 2400–2465 and 2562–2600). That includes the taskbar's islands. Each walk can take up to 35 ms on the UI thread, with up to 16 walks per thread per session, so opening Task View can cost another thread a few hundred milliseconds in the worst case. Limiting walks to the root that contains a `VirtualDesktopElementThemed`, or to the thread that showed Task View, would avoid this.
- **Incomplete restore on unload:** if a UI thread doesn't finish restoring within the 2-second wait in `Wh_ModBeforeUninit`, `Wh_ModUninit` drops its state. The modified properties, including the extended `MaxLength`, then stay until Explorer restarts. This happens when a long name is being edited during unload, since `SafeRestoreLimit` defers the restore. The README mentions it. With the restore run synchronously on each UI thread (item 2), only the active long-edit case remains.
- **Long names after disabling:** with the extended input limit, Windows may save names longer than the native field allows. Those names stay after the mod is disabled, and other places that show desktop names truncate them their own way. It would be useful to confirm while testing that Windows accepts and keeps names up to the 4,096 maximum, and to mention in the README that saved long names remain after the mod is disabled.



Code overview



For the maintainer: a map of the mod and what it touches outside its own process. Descriptive only — anything that needs a change is listed above. Line numbers refer to the mod source at commit `f6effe6`. This mod is new, so everything below is new.

**Code regions**

- Line 1–15: metadata. Targets `explorer.exe`, `amd64` only, and links `runtimeobject`, `ole32` and `oleaut32`.
- Line 17–150: README in English and Brazilian Portuguese, with an AI-assisted comparison image.
- Line 152–325: settings. A profile dropdown and a switch to override the preset limits, then three groups: `tv3General` (layout), `tv3Text` (font, wrapping, tooltip) and `tv3Editor` (rename field). Windhawk 2.0 annotations are written behind `#!` markers.
- Line 327–757: includes, then pure helpers with no Windows calls: the font-fitting search (`tv3fit::Choose`), profile presets, the slot budget, the rename-limit policy, `WorkGate`, the decimal-setting parser, and small retry/confirmation state machines.
- Line 760–846: `Config` / `ReadConfig`. Reads every setting and applies the profile preset.
- Line 849–1060: `FindGrid` / `GetGeometry`. Checks that the element sits in a `VirtualDesktopElementThemed` card's `MainGrid`, then computes the available width and height from the grid columns, the thumbnail and the close button.
- Line 1063–1427: `NativeMeasure` measures the name with a detached `TextBlock` at candidate font sizes. `Ownership` writes XAML properties only when they aren't bound or changed by someone else, and restores the originals. `WeakTarget` holds a weak or agile reference to an element. `RenameLimit` raises the rename `TextBox`'s `MaxLength`.
- Line 1430–1996: `FitCache` and `Entry::Update`. Per element: fit, property writes, readback verification with a one-time fallback, tooltip sync and restore.
- Line 1999–2186: the per-thread state registry, `Guard`, session timing, and `Track`, which registers a discovered name block or rename box on its UI thread.
- Line 2187–2397: `RestoreThread`; `Tick`, a time-sliced per-thread work loop that also restores on settings change and unload; and `ObserveInput`, which re-fits the rename box on keyboard, IME and focus messages.
- Line 2398–2669: discovery. Rate limiting per root, a budgeted tree `Walk`, `Calibrate` (creates a detached `TextBlock`/`TextBox` to learn the `this` layout of the hooks), `InspectRoot`, `TryCurrentWindow` and `CaptureDirect`.
- Line 2670–2934: hook templates and `InstallXaml`, with the `SYMBOL_HOOK` array for `Windows.UI.Xaml.dll`: XAML island/root `get_Content`/`put_Content`, `FrameworkElement` `get_Name`/`put_Name`, `TextBlock` `get_Text`/`put_Text` and `TextBox` `put_Text`. The symbols are resolved without hooks, then installed with `Wh_SetFunctionHook`.
- Line 2937–3034: hooks on `TaskViewHost::Show`, `XamlGamingTaskViewHost::Show` and `VirtualDesktopSwitcherHost::Show`, which start a discovery session, and `InstallHost` with the `SYMBOL_HOOK` array for `twinui.pcshell.dll`.
- Line 3035–3152: `DispatchMessageW` and `PeekMessageW` hooks that run `Tick`/`ObserveInput` on every Explorer message loop, and a `LoadLibraryExW` hook in `kernelbase.dll` that wakes the bootstrap worker. All three are installed by `InstallInfrastructure`.
- Line 3153–3252: the `Bootstrap` worker thread. It waits for the shell window and both modules, takes module references, resolves the symbols and calls `Wh_ApplyHookOperations`. This region also holds the wake-up and cleanup helpers.
- Line 3254–3363: Windhawk callbacks:
  - `Wh_ModInit` skips non-shell Explorer processes and installs the infrastructure hooks.
  - `Wh_ModAfterInit` starts the worker.
  - `Wh_ModSettingsChanged` reloads the settings.
  - `Wh_ModBeforeUninit` joins the worker and waits up to 2 seconds for the UI threads to restore.
  - `Wh_ModUninit` frees the per-thread state and the module references.
- Line 3366–3446: `static_assert`s that every global and thread-local variable is trivially destructible.

**Side effects of interest**

- None found. The mod only hooks functions inside `explorer.exe` and changes properties of the Task View desktop-name XAML elements. Its only messages are `WM_NULL` wake-ups posted to its own tracked UI threads and their windows (lines 3208–3221). Its only cross-process read is the owner PID of `GetShellWindow()` (lines 3045–3050).



---

**Next steps:**

- `/ai-review` - after pushing fixes, to get a review of the updated code. You can repeat this as many times as you need, but each review is thorough and usually there's no need for more than 2-3 iterations.
- `/ready-for-reviewer` - once you're satisfied with the state of the pull request, to hand it over to a human reviewer. If some findings above are left unaddressed, add a short note explaining why.

See the [review process](https://github.com/ramensoftware/windhawk/wiki/Mod-submission-review-process) for details.

Important: Each reply that was generated by AI must be disclosed by including the following text in the reply: "Generated by AI. Model: (ai-model-name)".