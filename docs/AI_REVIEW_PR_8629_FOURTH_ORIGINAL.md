# AI submission review — commit 926fdaf (received 2026-12-17)
Source: review pasted by the project owner; remote comment not independently verified.

> Good round. The following are now fixed:
>
> RetainImageForOrphan is gone, along with its checks in Wh_ModInit and the README. Nothing takes an extra reference on the mod's DLL anymore.
> A live owner thread without a usable endpoint now gets a recovery endpoint, created through a temporary thread-scoped WH_CALLWNDPROC hook (the RunFromWindowThread pattern), and then a synchronous kCleanup.
> A dead owner thread with no live delegates is abandoned without releasing its records off-thread.
> The element and editor watches now hold only weak references.
> Root LayoutUpdated walks stop once ContainerContentChanging on DesktopsList is bound.
> All the optional items from the last round are done: ARM64 wording, StringSetting, typed hooks, log prefix, setting key names, unused and test-harness code, asserts and repeated includes.
> One narrow unload case and the two maintainer decisions remain.
>
> 1. Unload can still hang on a dead owner thread whose delegates are still referenced. When DeadOwnerWitnesses isn't 0 for a dead owner, OwnerCleanup returns Wait (line 1329). CleanupOwners (lines 4003–4057) then sleeps and retries with no limit. Nothing runs on a dead thread, so the count only drops if another thread happens to release those XAML objects, which usually never happens. In that case Wh_ModBeforeUninit never returns: Windhawk's engine thread in Explorer stays blocked, and the mod can't be disabled or updated until Explorer restarts.
>
> The case is much narrower now. The mod holds only weak references, so this happens only if an owner thread exits while XAML still holds one of the mod's delegates. You asked the maintainer about this trade-off in the PR description. My recommendation is the same as last round:
>
> Give the wait a short limit. A delayed release by another thread would happen within it.
> After the limit, handle the owner like the zero-witness case (AbandonDead): keep its records allocated, log the witness count, and continue the unload.
> Windhawk requires the mod to be unloadable after Wh_ModUninit. A narrow risk that is logged is a better outcome than an engine thread that never comes back.
>
> 2. Overlap with existing mods (maintainer's call). The PR body and the README "Related mods" note (lines 75–79) explain how the mod differs from Task View Customizer, Taskbar Styler and CoverTabby (option 1). The PR now also says you haven't yet confirmed a response from Task View Customizer's author. If you contacted them, please add a link to that issue, PR or comment in the PR description (option 2). Whether this is enough is up to the maintainer; see Overlap with existing mods.
>
> 3. README image (maintainer's call). The PR says unmodified before/after screenshots are captured and their URLs are being prepared. Once they're online, putting them in the README (line 28) resolves this item. The labeled illustration can stay below them.
>
> Optional improvements
>
> Minor polish — none of this affects users, so it's your call.
>
> Single-file leftovers: the TV3_*_HPP include guards (lines 838, 931, 961, 1040, 1107 and 1268) serve no purpose in a single-file mod. Four #include lines are still in the middle of the file (lines 371, 544, 840–842 and 1109). Moving them to the include block at the top and dropping the guards would make the file read as one source.

Reviewer additionally provided a descriptive overview (commit 926fdaf): metadata, bilingual README, settings, event plumbing and pure policies, fitting/ownership, root and editor watches, owner-thread records, discovery, symbol hooks, private endpoint machinery, recovery/cleanup, host hooks, bootstrap, Windhawk callbacks and trivial-destructor assertions. No external side effects were found. The reviewer noted in-process Task View XAML and private window messages, temporary thread-scoped recovery, a fallback window enumeration filtering by own PID/thread, and GetShellWindow's owner PID read. No additional code changes requested by that descriptive overview.
