# Better Virtual Desktop Names

**Make Windows 11 Task View (Win+Tab) effortless to read and navigate.**

Give every virtual desktop a clear, descriptive name—without squeezing it into tiny labels—and scroll
smoothly through your desktop bar from anywhere in Task View, even while dragging a window to
another desktop. Everything works out of the box while keeping the native Windows 11 look and feel.

![Before and after / Antes e depois — illustrative comparison](https://raw.githubusercontent.com/GabriielEger/better-virtual-desktop-names/main/Better%20Virtual%20Desktop%20Names%20Comparison%20%28official%20image%29.png)

Illustrative comparison based on screenshots, with AI-assisted visual presentation; not an unmodified screenshot.

## What you get

- **More readable desktop names:** automatically uses available width, reduces font size gently, or
  wraps text onto multiple lines only when needed—short names keep their normal native size.
- **Longer names out of the box:** the rename field allows up to 256 character positions by default
  (adjustable up to 4,096, or unlimited input). Windows still decides which names can be saved.
- **Scroll desktops from anywhere:** use the mouse wheel anywhere in Task View—over window previews,
  empty space, or even while holding and dragging a window—to smoothly scroll the virtual desktop
  row at Windows' native wheel pace.
- **Full name on hover:** hover over a shortened name to see the full text when supported.
- **Easier renaming:** a wider editing field gives you more room to type and review your name.
- **Six ready-to-use profiles:** works great on the adaptive default, with full customization when
  you want it.
- **Native Windows feel:** preserves the Task View layout, leaves Alt+Tab window titles untouched,
  and uses zero global mouse hooks.

## Get started

1. Enable the mod in Windhawk on Windows 11 (x64; ARM64 untested).
2. Open Task View with **Win+Tab**. If it was already open or the mod is still starting, close and
   reopen it once initialization finishes.
3. Click any desktop name to rename it (try `Project planning and research` or `Study — languages
   and notes`), or spin the mouse wheel anywhere in Task View—including while dragging a window—to
   glide through your desktops.

That's it. The adaptive profile, extended rename input, and smooth anywhere scrolling are enabled by
default for new installations.

## Make it yours

| Profile | What it does |
| --- | --- |
| Adaptive (default) | Uses available width, then gentle single-line reduction, wrapping at normal size, and finally wrapping with limited reduction. |
| Readability first | Favors wrapping at normal size. |
| Single line | Fits names on one line without wrapping. |
| Wrap at normal size | Wraps without reducing the font. |
| Width only | Uses more width without changing native typography. |
| Custom | Lets you choose the fitting behavior yourself. |

Open **Settings** to change the profile, text sizing, spacing, tooltip, rename, and navigation
options. Under **Navigation**, **Scroll virtual desktops from anywhere in Task View** is enabled by
default and can be toggled off at any time. You can also turn off longer names or choose a finite
input limit. A limit of 0 removes the rename field's input cap, not Windows' own validation. A
native limit already greater than the configured value is never reduced. Most characters use one
position; some, such as emoji, use more (UTF-16 counting).

## Good to know

- Designed for native Windows 11 Task View on x64; unsupported builds may leave it inactive.
- **Related mods:** Task View Customizer changes the broader desktop-list appearance and behavior
  (including scroll animation speed on the same desktop list); this mod focuses on per-name adaptive
  fitting, rename input, and XAML-local anywhere desktop-row scrolling. Taskbar Styler can apply
  fixed styles to the same controls, but cannot express the complete adaptive fitting strategy.
  CoverTabby provides a different switcher experience; its custom desktop gallery is not modified.
  Avoid competing rules or overlapping scroll settings on the same controls; running both together
  may alter scroll animation timing and compatibility is not guaranteed.
- Long names may still be rejected or shortened by Windows when saved. If a name cannot fit legibly,
  it may still show an ellipsis. The full-name tooltip is conditional on the available control and
  settings.
- Long names accepted and saved by Windows may remain after disabling the mod. Other Windows
  surfaces may display them truncated.
- Finish or cancel a long rename before reducing the limit or disabling the mod. Disable to return
  to the native appearance; if it does not fully return, save your work and restart Explorer.

No built-in telemetry or direct changes to stored desktop names.

## Install locally

If you have the standalone source, create or open a local mod in Windhawk, paste the entire
`.wh.cpp` file into `mod.wh.cpp`, then compile. Back up existing source/settings and disable
duplicate versions first.

[Português (Brasil)](README.pt-BR.md) · [Advanced settings reference (Portuguese)](docs/SETTINGS_REFERENCE.pt-BR.md)
