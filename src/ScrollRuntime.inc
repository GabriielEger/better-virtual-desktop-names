// SPDX-License-Identifier: GPL-3.0-only
// Experimental Task View anywhere wheel scrolling (SCROLL-01).
// Scoped strictly to a positively proved native TaskViewTimeline surface and
// its DesktopsList ScrollViewer on the owning UI thread. No global input hooks.
struct ScrollSignal {
    tv3events::native::OwnerThread owner;
    HWND window;
    void* const rootId;
    const std::atomic<bool>& deliveryStopped;
    bool stopped = false;
    tv3scroll::BurstState burst{};
    WeakTarget surface, bar, list, viewer;
    ScrollSignal(HWND hwnd, void* id, const std::atomic<bool>& stoppedFlag,
                 x::FrameworkElement const& surf,
                 x::FrameworkElement const& barEl,
                 c::ListView const& listEl,
                 c::ScrollViewer const& viewerEl)
        : window(hwnd),
          rootId(id),
          deliveryStopped(stoppedFlag),
          surface(surf),
          bar(barEl),
          list(listEl),
          viewer(viewerEl) {}
};

struct ScrollWatch {
    std::shared_ptr<ScrollSignal> signal;
    tv3events::CallbackWitness<1> witness;
    std::optional<winrt::event_token> wheelToken;
    bool attached = false;

    ScrollWatch(HWND hwnd, void* rootId, const std::atomic<bool>& stoppedFlag,
                x::FrameworkElement const& surf,
                x::FrameworkElement const& barEl,
                c::ListView const& listEl,
                c::ScrollViewer const& viewerEl)
        : signal(std::make_shared<ScrollSignal>(
              hwnd, rootId, stoppedFlag, surf, barEl, listEl, viewerEl)) {}

    bool Attach() noexcept;
    bool Detach() noexcept {
        if (!signal->owner.Current()) return false;
        signal->stopped = true;
        tv3scroll::ResetBurst(signal->burst);
        try {
            auto surf = signal->surface.get();
            if (!surf) {
                if (witness.Live()) return false;
                wheelToken.reset();
                attached = false;
                return true;
            }
            if (wheelToken) {
                auto iface = surf.as<x::IUIElement>();
                auto abi = tv3events::native::Abi(iface);
                if (SUCCEEDED(abi->remove_PointerWheelChanged(*wheelToken)))
                    wheelToken.reset();
            }
            attached = false;
            return !wheelToken && !witness.Live();
        } catch (...) {
            return false;
        }
    }
    ~ScrollWatch() {
        if (witness.Live())
            Wh_Log(L"Unexpected scroll delegate lifetime");
    }
};

static void DeleteScrollWatch(ScrollWatch* p) noexcept { delete p; }
static bool DetachScrollWatch(ScrollWatch& w) noexcept { return w.Detach(); }
static unsigned LiveScrollWitnesses(ScrollWatch const& w) noexcept {
    return w.witness.Live();
}

static bool IsDesktopCardOrItem(x::DependencyObject const& node) noexcept {
    try {
        if (node.try_as<c::ListViewItem>() || node.try_as<c::TextBox>())
            return true;
        if (auto fe = node.try_as<x::FrameworkElement>()) {
            if (IsTarget(fe.Name())) return true;
            if (winrt::get_class_name(fe) ==
                L"WindowsInternal.ComposableShell.Experiences.Switcher."
                L"VirtualDesktopElementThemed")
                return true;
        }
    } catch (...) {}
    return false;
}

static bool IsDescendantOf(x::DependencyObject const& child,
                           x::DependencyObject const& ancestor,
                           unsigned maxHops = tv3scroll::kMaxAncestorHops) noexcept {
    try {
        auto cur = child;
        for (unsigned hop = 0; cur && hop <= maxHops; ++hop) {
            if (cur == ancestor) return true;
            cur = m::VisualTreeHelper::GetParent(cur);
        }
    } catch (...) {}
    return false;
}

// Locate the single canonical ScrollViewer belonging to DesktopsList's own
// template (or an enclosing ScrollViewer strictly inside VirtualDesktopBar if
// the list template delegates horizontal scrolling to its bar container).
// Never descend into desktop cards/items/TextBoxes and reject ambiguous
// multiple candidates or unsupported RTL / non-horizontal viewers.
static c::ScrollViewer FindDesktopListScrollViewer(
    x::FrameworkElement const& bar,
    c::ListView const& list,
    x::XamlRoot const& expectedRoot,
    PCWSTR& reason) noexcept {
    reason = L"ok";
    if (!list || !expectedRoot || !list.IsLoaded()) {
        reason = L"list_unloaded";
        return nullptr;
    }
    try {
        if (list.XamlRoot() != expectedRoot) {
            reason = L"root_mismatch";
            return nullptr;
        }
        WalkBudget budget;
        budget.maxNodes = 128;
        budget.maxMs = 4;
        std::vector<std::pair<x::DependencyObject, unsigned>> queue;
        queue.emplace_back(list, 0);
        c::ScrollViewer found{nullptr};
        unsigned matches = 0;
        for (size_t i = 0; i < queue.size(); ++i) {
            auto [node, depth] = queue[i];
            if (!budget.Available(depth)) break;
            ++budget.count;
            if (!node) continue;
            if (depth > 0 && IsDesktopCardOrItem(node)) continue;
            if (auto sv = node.try_as<c::ScrollViewer>()) {
                if (sv.IsLoaded() && sv.XamlRoot() == expectedRoot) {
                    ++matches;
                    if (matches > 1) {
                        reason = L"ambiguous_viewer";
                        return nullptr; // reject ambiguity
                    }
                    found = sv;
                }
                continue; // do not look for nested ScrollViewers inside it
            }
            int count = m::VisualTreeHelper::GetChildrenCount(node);
            for (int j = 0; j < count && queue.size() < budget.maxNodes &&
                            budget.Available(depth + 1); ++j)
                queue.emplace_back(m::VisualTreeHelper::GetChild(node, j), depth + 1);
        }
        bool innerHorizDisabled = false;
        if (found && matches == 1) {
            if (found.HorizontalScrollMode() == c::ScrollMode::Disabled) {
                innerHorizDisabled = true;
                found = nullptr;
            } else if (found.FlowDirection() != x::FlowDirection::LeftToRight) {
                reason = L"rtl";
                return nullptr;
            } else if (auto panel = list.ItemsPanelRoot();
                       panel && !IsDescendantOf(panel, found, 32)) {
                reason = L"panel_mismatch";
                return nullptr;
            } else {
                return found;
            }
        }
        // Fallback strictly within VirtualDesktopBar: check whether DesktopsList
        // is wrapped by a single canonical horizontal ScrollViewer inside bar.
        if (bar) {
            c::ScrollViewer ancestorFound{nullptr};
            unsigned ancestorMatches = 0;
            auto cur = m::VisualTreeHelper::GetParent(list);
            for (unsigned hop = 0; cur && hop < 16; ++hop) {
                if (auto sv = cur.try_as<c::ScrollViewer>()) {
                    if (sv.IsLoaded() && sv.XamlRoot() == expectedRoot &&
                        sv.HorizontalScrollMode() != c::ScrollMode::Disabled) {
                        ++ancestorMatches;
                        if (ancestorMatches > 1) {
                            reason = L"ambiguous_ancestor_viewer";
                            return nullptr;
                        }
                        ancestorFound = sv;
                    }
                }
                if (cur == bar) break;
                cur = m::VisualTreeHelper::GetParent(cur);
            }
            if (ancestorFound && ancestorMatches == 1) {
                if (ancestorFound.FlowDirection() != x::FlowDirection::LeftToRight) {
                    reason = L"rtl";
                    return nullptr;
                }
                return ancestorFound;
            }
        }
        reason = innerHorizDisabled ? L"horiz_disabled" : L"no_viewer";
        return nullptr;
    } catch (...) {
        reason = L"exception";
        return nullptr;
    }
}

static bool HasActiveTextEditOrIme(ThreadState& s,
                                   x::XamlRoot const& xr) noexcept {
    for (auto const& item : s.entries) {
        auto const& t = *item.second;
        if (t.ime && t.ime->signal && t.ime->signal->composing) return true;
        if (t.entry.editor) {
            try {
                if (auto e = t.entry.weak.get()) {
                    if (auto box = e.try_as<c::TextBox>();
                        box && box.FocusState() != x::FocusState::Unfocused)
                        return true;
                }
            } catch (...) {
                return true; // fail safe on ambiguous editor state
            }
        }
    }
    try {
        if (auto focused = x::Input::FocusManager::GetFocusedElement(xr)) {
            if (focused.try_as<c::TextBox>() ||
                focused.try_as<c::RichEditBox>() ||
                focused.try_as<c::PasswordBox>())
                return true;
        }
    } catch (...) {}
    return false;
}

struct WheelOriginResult {
    bool eligible = false;
    bool inStrip = false;
    bool inProtected = false;
};

static WheelOriginResult ClassifyWheelOrigin(
    x::DependencyObject const& orig,
    x::FrameworkElement const& surface,
    x::FrameworkElement const& bar,
    c::ListView const& list,
    c::ScrollViewer const& viewer) noexcept {
    WheelOriginResult res{};
    if (!orig || !surface) return res;
    try {
        auto cur = orig;
        for (unsigned hop = 0; cur && hop <= tv3scroll::kMaxAncestorHops; ++hop) {
            if (cur.try_as<c::TextBox>() || cur.try_as<c::RichEditBox>() ||
                cur.try_as<c::PasswordBox>() || cur.try_as<c::Slider>() ||
                cur.try_as<c::ComboBox>() ||
                cur.try_as<c::MenuFlyoutPresenter>() ||
                cur.try_as<c::Primitives::Popup>() ||
                cur.try_as<c::Primitives::ScrollBar>()) {
                res.inProtected = true;
                return res;
            }
            if (auto sv = cur.try_as<c::ScrollViewer>(); sv && sv != viewer) {
                if (sv.VerticalScrollMode() != c::ScrollMode::Disabled &&
                    sv.ScrollableHeight() > tv3scroll::kMinOffsetChange) {
                    res.inProtected = true;
                    return res;
                }
            }
            if (cur == surface) {
                res.eligible = true;
                return res;
            }
            if (cur == bar || cur == list || cur == viewer) {
                res.inStrip = true;
            } else if (auto fe = cur.try_as<x::FrameworkElement>()) {
                if (DesktopBar(fe) || fe.Name() == L"DesktopsList" ||
                    IsTarget(fe.Name()) ||
                    winrt::get_class_name(fe) ==
                        L"WindowsInternal.ComposableShell.Experiences.Switcher."
                        L"VirtualDesktopElementThemed") {
                    res.inStrip = true;
                }
            }
            cur = m::VisualTreeHelper::GetParent(cur);
        }
    } catch (...) {
        return {};
    }
    return res;
}

static bool AnyScrollModifierPressed() noexcept {
    return (GetKeyState(VK_CONTROL) < 0) || (GetKeyState(VK_SHIFT) < 0) ||
           (GetKeyState(VK_MENU) < 0) || (GetKeyState(VK_LWIN) < 0) ||
           (GetKeyState(VK_RWIN) < 0);
}

static void HandleScrollWheel(
    std::shared_ptr<ScrollSignal> const& state,
    x::Input::PointerRoutedEventArgs const& args) noexcept {
    if (!state || !args) return;
    if (!scrollEnabled.load() || !nativeReady.load() || stopping.load() ||
        state->deliveryStopped.load() || state->stopped ||
        !state->owner.Owns(state->window))
        return;
    if (!local || local->endpoint.load() != state->window ||
        local->cleaned.load() || local->deliveryStopped.load() ||
        local->generation != generation.load() || !local->cfg.scrollAnywhere)
        return;
    Guard guard;
    if (!guard) return;
    try {
        auto surf = state->surface.get();
        auto bar = state->bar.get();
        auto listObj = state->list.get();
        auto viewerObj = state->viewer.get();
        auto list = listObj ? listObj.try_as<c::ListView>() : c::ListView{nullptr};
        auto viewer = viewerObj ? viewerObj.try_as<c::ScrollViewer>() : c::ScrollViewer{nullptr};
        if (!surf || !bar || !list || !viewer) return;
        const bool surfLoaded =
            surf.IsLoaded() && surf.Visibility() == x::Visibility::Visible;
        auto xr = surf.XamlRoot();
        const bool sameRoot = xr && bar.XamlRoot() == xr &&
                              list.XamlRoot() == xr && viewer.XamlRoot() == xr;
        const bool viewerLive =
            sameRoot && list.IsLoaded() && viewer.IsLoaded() &&
            viewer.Visibility() == x::Visibility::Visible;

        tv3scroll::RouteContext ctx{};
        ctx.featureEnabled = scrollEnabled.load() && local->cfg.scrollAnywhere;
        ctx.modReady = nativeReady.load();
        ctx.stopping = stopping.load();
        ctx.deliveryStopped = state->deliveryStopped.load() || state->stopped;
        ctx.generationCurrent = local->generation == generation.load();
        ctx.onOwnerThread = state->owner.Current();
        ctx.bindingValid = !state->stopped;
        ctx.surfaceActive = surfLoaded && sameRoot;
        ctx.viewerValid = viewerLive;
        if (!ctx.surfaceActive || !ctx.viewerValid) return;

        ctx.viewerHorizontalEnabled =
            viewer.HorizontalScrollMode() != c::ScrollMode::Disabled;
        ctx.isRtl = viewer.FlowDirection() != x::FlowDirection::LeftToRight;
        ctx.alreadyHandled = args.Handled();
        if (ctx.alreadyHandled) return;

        auto point = args.GetCurrentPoint(nullptr);
        if (!point) return;
        ctx.isMouseDevice =
            point.PointerDevice().PointerDeviceType() ==
            winrt::Windows::Devices::Input::PointerDeviceType::Mouse;
        auto props = point.Properties();
        const bool leftDrag = props.IsLeftButtonPressed();
        // Allow left-button press so users can smoothly scroll the desktop bar
        // while dragging a window thumbnail to another virtual desktop, both
        // outside and over the desktop tiles strip (where native ScrollViewer
        // leaves PointerWheelChanged unhandled during drag). Text selection,
        // scrollbar drag, popups and non-drag strip hover remain excluded.
        ctx.buttonOrDragOrCapture =
            props.IsRightButtonPressed() || props.IsMiddleButtonPressed() ||
            props.IsXButton1Pressed() || props.IsXButton2Pressed();
        ctx.isHorizontalWheel = props.IsHorizontalMouseWheel();
        ctx.wheelDelta = static_cast<double>(props.MouseWheelDelta());

        auto orig = args.OriginalSource().try_as<x::DependencyObject>();
        auto origin = ClassifyWheelOrigin(orig, surf, bar, list, viewer);
        ctx.originEligible = origin.eligible;
        ctx.inDesktopStrip = origin.inStrip && !leftDrag;
        ctx.inProtectedControl = origin.inProtected;

        ctx.editingOrIme = HasActiveTextEditOrIme(*local, xr);
        ctx.modifierPressed = AnyScrollModifierPressed();

        const auto now = GetTickCount64();
        const double observed = viewer.HorizontalOffset();
        const double limit = viewer.ScrollableWidth();
        const double viewport = viewer.ViewportWidth();
        UINT wheelLines = tv3scroll::kDefaultWheelScrollLines;
        if (!SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &wheelLines, 0))
            wheelLines = tv3scroll::kDefaultWheelScrollLines;
        ctx.scrollableWidth = limit;
        ctx.pixelsPerNotch = tv3scroll::ComputePixelsPerNotch(viewport, wheelLines);
        ctx.currentOffset = tv3scroll::EffectiveOffset(
            state->burst, observed, limit, now, ctx.wheelDelta);

        const auto decision = tv3scroll::EvaluateRoute(ctx);
        if (!decision.shouldRequest) {
            auto& budget = decision.reject == tv3scroll::RouteReject::NoMovement
                               ? scrollMoveTraces
                               : scrollTraces;
            const unsigned cap =
                decision.reject == tv3scroll::RouteReject::NoMovement ? 16u : 32u;
            if (budget.fetch_add(1) < cap)
                Wh_Log(L"SCROLL reject owner=%lu code=%d scrollable=%.1f offset=%.1f delta=%.0f",
                       local->tid, static_cast<int>(decision.reject),
                       limit, observed, ctx.wheelDelta);
            return;
        }

        bool accepted = false;
        bool callOk = false;
        try {
            accepted = viewer.ChangeView(
                winrt::box_value(decision.target)
                    .as<f::IReference<double>>(),
                nullptr, nullptr, false);
            callOk = true;
        } catch (...) {
            tv3scroll::ResetBurst(state->burst);
            return;
        }
        if (tv3scroll::ShouldMarkHandled(callOk, accepted)) {
            tv3scroll::RecordAccepted(state->burst, observed, decision.target, now);
            if (scrollMoveTraces.fetch_add(1) < 16)
                Wh_Log(L"SCROLL move owner=%lu offset=%.1f->%.1f scrollable=%.1f",
                       local->tid, observed, decision.target, limit);
            try {
                args.Handled(true);
            } catch (...) {
                // View change already accepted; do not reissue or roll back.
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL handled write failed after accepted ChangeView owner=%lu",
                           local->tid);
            }
        } else {
            tv3scroll::ResetBurst(state->burst);
            if (scrollTraces.fetch_add(1) < 32)
                Wh_Log(L"SCROLL changeview_rejected owner=%lu target=%.1f scrollable=%.1f",
                       local->tid, decision.target, limit);
        }
    } catch (...) {
        tv3scroll::ResetBurst(state->burst);
    }
}

bool ScrollWatch::Attach() noexcept {
    try {
        if (!signal->owner.Current() || wheelToken || witness.Live())
            return false;
        auto surf = signal->surface.get();
        if (!surf) return false;
        auto state = signal;
        auto w = witness.New(0);
        wheelToken = surf.PointerWheelChanged(x::Input::PointerEventHandler{
            [state, w](auto const&, x::Input::PointerRoutedEventArgs const& args) noexcept {
                (void)w;
                HandleScrollWheel(state, args);
            }});
        attached = true;
        return true;
    } catch (...) {
        return false;
    }
}

static bool ScrollBindingStillValid(ScrollWatch const& watch,
                                    x::FrameworkElement const& surface) noexcept {
    if (!watch.attached || !watch.signal || watch.signal->stopped) return false;
    try {
        auto surf = watch.signal->surface.get();
        auto bar = watch.signal->bar.get();
        auto listObj = watch.signal->list.get();
        auto viewerObj = watch.signal->viewer.get();
        auto list = listObj ? listObj.try_as<c::ListView>() : c::ListView{nullptr};
        auto viewer = viewerObj ? viewerObj.try_as<c::ScrollViewer>() : c::ScrollViewer{nullptr};
        if (!surf || surf != surface || !bar || !list || !viewer) return false;
        if (!surf.IsLoaded() || !list.IsLoaded() || !viewer.IsLoaded()) return false;
        auto xr = surf.XamlRoot();
        if (!xr || bar.XamlRoot() != xr || list.XamlRoot() != xr ||
            viewer.XamlRoot() != xr)
            return false;
        return viewer.HorizontalScrollMode() != c::ScrollMode::Disabled &&
               viewer.FlowDirection() == x::FlowDirection::LeftToRight;
    } catch (...) {
        return false;
    }
}

static bool HasScrollBindingForXamlRoot(ThreadState const& s,
                                        void* excludeKey,
                                        x::XamlRoot const& xr) noexcept {
    if (!xr) return false;
    for (auto const& item : s.pendingRoots) {
        if (item.first == excludeKey || !item.second.scrollWatch ||
            !item.second.scrollWatch->attached)
            continue;
        try {
            if (auto surf = item.second.scrollWatch->signal->surface.get();
                surf && surf.XamlRoot() == xr)
                return true;
        } catch (...) {}
    }
    return false;
}

// Reconcile experimental scroll subscriptions on the owning UI thread.
// Always runs on owner work so OFF fences and detaches even if fitting
// settings restoration is deferred by active IME composition.
static void ReconcileScroll(ThreadState& s) noexcept {
    if (stopping.load() || s.cleaned.load() || s.deliveryStopped.load()) return;
    const bool enabled = scrollEnabled.load();
    if (!enabled) {
        for (auto& item : s.pendingRoots) {
            item.second.scrollAttempts = 0;
            if (item.second.scrollWatch && item.second.DetachScroll()) {
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL detached reason=disabled owner=%lu", s.tid);
            }
        }
        return;
    }
    const bool genCurrent = s.generation == generation.load();
    if (!genCurrent || !s.cfg.scrollAnywhere) return;

    for (auto& item : s.pendingRoots) {
        auto& candidate = item.second;
        try {
            auto root = candidate.root.get();
            const bool isTimeline = root && TimelineRoot(root);
            const bool loaded = isTimeline && root.IsLoaded();
            if (!loaded) {
                if (candidate.scrollWatch && candidate.DetachScroll()) {
                    if (scrollTraces.fetch_add(1) < 32)
                        Wh_Log(L"SCROLL detached reason=unloaded owner=%lu", s.tid);
                }
                if (isTimeline) candidate.scrollAttempts = 0;
                continue;
            }
            if (candidate.scrollWatch) {
                if (ScrollBindingStillValid(*candidate.scrollWatch, root))
                    continue;
                if (!candidate.DetachScroll()) continue;
                candidate.scrollAttempts = 0;
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL detached reason=stale owner=%lu", s.tid);
            }
            if (!tv3scroll::AllowScrollDiscovery(
                    enabled, genCurrent, loaded, candidate.scrollWatch != nullptr,
                    candidate.scrollAttempts))
                continue;
            auto xr = root.XamlRoot();
            if (!xr) {
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL skip owner=%lu reason=no_xamlroot", s.tid);
                continue;
            }
            if (HasScrollBindingForXamlRoot(s, item.first, xr))
                continue;
            ++candidate.scrollAttempts;
            auto bar = TimelineBar(root);
            if (!bar) {
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL skip owner=%lu attempt=%u reason=no_bar",
                           s.tid, candidate.scrollAttempts);
                continue;
            }
            WalkBudget listBudget;
            listBudget.maxNodes = 512;
            listBudget.maxMs = 4;
            auto list = FindDesktopList(bar, listBudget);
            if (!list) {
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL skip owner=%lu attempt=%u reason=no_list",
                           s.tid, candidate.scrollAttempts);
                continue;
            }
            PCWSTR viewerReason = L"ok";
            auto viewer = FindDesktopListScrollViewer(bar, list, xr, viewerReason);
            if (!viewer) {
                if (scrollTraces.fetch_add(1) < 32)
                    Wh_Log(L"SCROLL skip owner=%lu attempt=%u reason=%ls",
                           s.tid, candidate.scrollAttempts, viewerReason);
                continue;
            }

            candidate.scrollWatch.reset(new ScrollWatch(
                s.endpoint.load(), item.first, s.deliveryStopped,
                root, bar, list, viewer));
            if (!candidate.scrollWatch->Attach()) {
                Wh_Log(L"SCROLL attach failed owner=%lu", s.tid);
                candidate.DetachScroll();
            } else if (scrollTraces.fetch_add(1) < 32) {
                Wh_Log(L"SCROLL bound owner=%lu scrollable=%.1f", s.tid,
                       viewer.ScrollableWidth());
            }
        } catch (...) {
            DiscoveryError(L"reconcile scroll");
        }
    }
}
