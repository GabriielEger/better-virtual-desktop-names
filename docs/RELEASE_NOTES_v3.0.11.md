# Better Virtual Desktop Names v3.0.11

Make Windows 11 Task View (`Win+Tab`) easier to read and navigate with adaptive desktop name fitting, longer rename input limits, and smooth mouse-wheel scrolling from anywhere in Task View.

### Highlights
- **Adaptive desktop names**: automatically uses available tile width and progressively adjusts font size or wrapping so long names stay legible while short names keep their native appearance.
- **Longer rename input**: raises the Task View rename field limit to 256 characters by default (configurable up to 4,096 or unlimited `0`), while respecting Windows' own save validation.
- **Smooth scroll anywhere**: scroll the virtual desktop strip with the mouse wheel from anywhere in Task View — over window previews, empty space, or while dragging a window thumbnail onto another desktop.
- **Six built-in profiles & full-name tooltips**: switch between Adaptive, Maximum readability, Single line, Wrap at normal size, Width only, or Custom, with hover tooltips when names still ellipsize.

### Reliability & Compatibility
- Runs strictly inside Task View's XAML lifecycle with zero global input hooks, zero synthetic input, and clean unload/reload restoration.
- Documented compatibility notes alongside Task View Customizer, Windows 11 Taskbar Styler, and CoverTabby.

### Quick Install
1. Install [Windhawk](https://windhawk.net/) on Windows 11 (x64).
2. Install **Better Virtual Desktop Names** (`task-view-desktop-name-fixes`) from the Windhawk catalog, or import `task-view-desktop-name-fixes.wh.cpp` from the release assets below.
3. Press `Win+Tab` to start using adaptive names and smooth anywhere scrolling immediately.

Verified with 132 Python tests, 4 C++23 suites, and 0 warnings on Windhawk Clang 20.1.3 — see [CHANGELOG.md](../CHANGELOG.md) and [README.pt-BR.md](../README.pt-BR.md).
