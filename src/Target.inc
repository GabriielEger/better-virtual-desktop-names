struct Key {
    winrt::hstring text, family, language;
    double width{}, height{}, singleHeight{}, normal{}, reserve{}, dpi{},
        nativeLine{}, nativeFont{};
    int weight{}, style{}, stretch{}, spacing{}, flow{}, bounds{},
        nativeStack{};
    bool scale{}, editor{};
    size_t textLength{};
    x::Thickness padding{};
    bool Same(Key const& a) const {
        return textLength == a.textLength && text == a.text &&
               family == a.family && language == a.language &&
               width == a.width && height == a.height &&
               singleHeight == a.singleHeight &&
               Equal(nativeLine, a.nativeLine) &&
               nativeStack == a.nativeStack && Equal(normal, a.normal) &&
               Equal(nativeFont, a.nativeFont) && reserve == a.reserve &&
               Equal(dpi, a.dpi) && weight == a.weight && style == a.style &&
               stretch == a.stretch && spacing == a.spacing && flow == a.flow &&
               bounds == a.bounds && scale == a.scale && editor == a.editor &&
               Equal(padding, a.padding);
    }
};
struct FitCache {
    std::vector<std::pair<Key, Result>> items;
    std::optional<Result> Find(Key const& k) const {
        if (!tv3refine::CanCache(k.textLength))
            return {};
        for (auto const& item : items)
            if (item.first.Same(k))
                return item.second;
        return {};
    }
    void Put(Key const& k, Result const& r) {
        if (!tv3refine::CanCache(k.textLength))
            return;
        auto units = [](Key const& key) {
            return key.text.size() + key.family.size() + key.language.size();
        };
        size_t total = units(k);
        if (total > tv3refine::cacheUnits)
            return;
        for (auto const& item : items)
            total += units(item.first);
        while (!items.empty() && (items.size() >= tv3refine::cacheEntries ||
                                  total > tv3refine::cacheUnits)) {
            total -= units(items.front().first);
            items.erase(items.begin());
        }
        items.emplace_back(k, r);
    }
};
struct Entry {
    WeakTarget weak;
    bool editor{}, have{}, failed{}, pendingLimitRestore{};
    ULONGLONG lastLimitRetry{};
    double originalFont{}, initialDpi{}, originalLine{};
    x::LineStackingStrategy originalStack = x::LineStackingStrategy::MaxHeight;
    x::Thickness originalMargin{};
    Ownership own, tooltipOwn;
    RenameLimit renameLimit;
    std::optional<Key> key;
    std::optional<Result> result;
    std::optional<Geometry> native, sample;
    ULONGLONG sampleAt{}, verifyAt{}, firstFitStart = GetTickCount64();
    bool geometryUnavailableLogged{}, geometryConfirmLogged{};
    tv3stable::Request request;
    unsigned appliedRevision{}, verifyRevision{},
        environmentRevision{};
    std::optional<unsigned> recapturedRevision;
    // Observation deduplication is independent of the fit key. If a request
    // expires without a successful fit, unchanged text must not restart it
    // forever. Text beyond the measurement limit is tracked by length only.
    tv3refine::TextObservation<winrt::hstring> observedText;
    std::optional<tv3refine::Environment> observedEnvironment;
    bool NewTextMismatch(winrt::hstring const& text) {
        return observedText.Changed(text, MatchText(text));
    }
    tv3refine::TrimConfirmation trimConfirmation;
    std::optional<tv3refine::Environment> environment;
    tv3refine::EnvironmentChange envChange;
    bool MatchText(winrt::hstring const& text) const {
        return key && key->textLength == text.size() &&
               (!tv3refine::CanCache(text.size()) || key->text == text);
    }
    void SyncTooltip(c::TextBlock const& tb, Config const& cfg, bool trimmed) {
        auto prop = &c::ToolTipService::ToolTipProperty;
        auto text = tb.Text();
        if (cfg.tooltip && trimmed && tv3refine::CanCache(text.size())) {
            bool already = std::any_of(
                tooltipOwn.saved.begin(), tooltipOwn.saved.end(),
                [&](auto const& record) { return record.property == prop; });
            if (already || !c::ToolTipService::GetToolTip(tb))
                tooltipOwn.Put(tb, prop, text);
        } else
            tooltipOwn.RestoreOne(tb, prop);
    }
    explicit Entry(x::FrameworkElement const& e, bool ed)
        : weak(e), editor(ed) {
        request.Start(GetTickCount64());
    }
    bool Restore(x::FrameworkElement const& e) noexcept {
        bool renameOk = renameLimit.Restore(e);
        pendingLimitRestore = !renameOk;
        bool layoutOk = RestoreLayout(e);
        return renameOk && layoutOk;
    }
    // Settings must not freeze all display names because one editor has long
    // active input. Its cap alone can remain deferred until safe to restore.
    bool RestoreForSettings(x::FrameworkElement const& e, bool resetRename) noexcept {
        if (editor && resetRename) {
            pendingLimitRestore = !renameLimit.Restore(e);
            lastLimitRetry = GetTickCount64();
        }
        return RestoreLayout(e);
    }
    void ApplyRenameLimit(c::TextBox const& ed, Config const& cfg) noexcept {
        if (pendingLimitRestore) {
            try {
                if (!tv3refine::SafeRestoreLimit(renameLimit.original, ed.Text().size(),
                        ed.IsLoaded() && ed.FocusState() != x::FocusState::Unfocused))
                    return;
                const auto now = GetTickCount64();
                if (now - lastLimitRetry < 250)
                    return;
                lastLimitRetry = now;
                if (!renameLimit.Restore(ed))
                    return;
                pendingLimitRestore = false;
            } catch (...) { return; }
        }
        try {
            // Caller has verified the exact native card; increasing the cap
            // does not require visible geometry or a loaded editor.
            renameLimit.Apply(ed, cfg);
        } catch (...) { /* safe no-op on disconnected editor */ }
    }
    bool RestoreLayout(x::FrameworkElement const& e) noexcept {
        const bool tooltipOk = tooltipOwn.Restore(e);
        const bool layoutOk = own.Restore(e);
        if (!tooltipOk || !layoutOk)
            return false;
        have = false;
        key.reset();
        result.reset();
        native.reset();
        sample.reset(); sampleAt = 0;
        geometryUnavailableLogged = geometryConfirmLogged = false;
        environment.reset();
        envChange.pending.reset();
        observedText.Reset();
        observedEnvironment.reset();
        verifyAt = 0;
        ++appliedRevision;
        return true;
    }
    template <class T>
    Key MakeKey(T const& t, Geometry const& g, double normal) {
        Key k{};
        auto text = t.Text();
        k.textLength = text.size();
        if (tv3refine::CanCache(k.textLength))
            k.text = text;
        k.family = t.FontFamily().Source();
        k.language = t.Language();
        k.width = g.width;
        k.height = g.height;
        k.singleHeight = g.singleHeight;
        k.nativeLine = originalLine;
        k.nativeStack = static_cast<int>(originalStack);
        k.normal = normal;
        k.nativeFont = originalFont;
        k.reserve = g.reserve;
        k.editor = editor;
        auto root = t.XamlRoot();
        k.dpi = root ? root.RasterizationScale() : 1.;
        k.weight = t.FontWeight().Weight;
        k.style = static_cast<int>(t.FontStyle());
        k.stretch = static_cast<int>(t.FontStretch());
        k.spacing = t.CharacterSpacing();
        k.flow = static_cast<int>(t.FlowDirection());
        k.scale = t.IsTextScaleFactorEnabled();
        k.padding = t.Padding();
        return k;
    }
    bool ApplyWidth(x::FrameworkElement const& e,
                    Geometry const& g,
                    Config const& cfg,
                    bool wrap) {
        auto margin = originalMargin;
        if (wrap && g.height > g.singleHeight) {
            margin.Top = margin.Bottom = 0.;
        }
        if (editor ? !cfg.editorExpand : !cfg.expand) {
            if (!editor)
                return own.Put(e, &x::FrameworkElement::MarginProperty, margin);
            return true;
        }
        if (g.span != g.originalSpan &&
            !own.Put(e, &c::Grid::ColumnSpanProperty, g.span))
            return false;
        // Hard cap first. Width + margins never exceeds the original cell.
        if (e.MinWidth() > g.width &&
            !own.Put(e, &x::FrameworkElement::MinWidthProperty, 0.))
            return false;
        if (!own.Put(e, &x::FrameworkElement::MaxWidthProperty, g.width))
            return false;
        return own.Put(e, &x::FrameworkElement::WidthProperty,
                       cfg.explicitWidth && g.explicitSafe
                           ? g.width
                           : std::numeric_limits<double>::quiet_NaN()) &&
               own.Put(
                   e, &x::FrameworkElement::MarginProperty,
                   x::Thickness{g.left, margin.Top, g.right, margin.Bottom}) &&
               own.Put(e, &x::FrameworkElement::HorizontalAlignmentProperty,
                       x::HorizontalAlignment::Stretch);
    }
    bool ApplyDisplay(c::TextBlock const& tb,
                      Geometry const& g,
                      Result const& r,
                      Config const& cfg) {
        // Do not set Height/VerticalAlignment or expand the native row/card.
        if (r.wrap) {
            if (tb.MinHeight() > g.height &&
                !own.Put(tb, &x::FrameworkElement::MinHeightProperty, 0.))
                return false;
            if (!own.Put(tb, &x::FrameworkElement::MaxHeightProperty, g.height))
                return false;
        } else {
            if (!own.RestoreOne(tb, &x::FrameworkElement::MinHeightProperty) ||
                !own.RestoreOne(tb, &x::FrameworkElement::MaxHeightProperty))
                return false;
        }
        // Restore the actual native property instead of pinning an unnecessary local value.
        if (Equal(r.font, originalFont)) {
            if (!own.RestoreOne(tb, &c::TextBlock::FontSizeProperty))
                return false;
            if (!Equal(tb.FontSize(), r.font))
                return false;  // native/external change: do not overwrite it
        } else if (!own.Put(tb, &c::TextBlock::FontSizeProperty, r.font))
            return false;
        if (!own.Put(
                tb, &c::TextBlock::TextWrappingProperty,
                r.wrap ? x::TextWrapping::Wrap : x::TextWrapping::NoWrap) ||
            !own.Put(tb, &c::TextBlock::MaxLinesProperty, r.lines) ||
            !own.Put(tb, &c::TextBlock::TextTrimmingProperty,
                     x::TextTrimming::CharacterEllipsis))
            return false;
        if (r.wrap)
            return own.Put(tb, &c::TextBlock::LineHeightProperty,
                           r.font * cfg.lineFactor) &&
                   own.Put(tb, &c::TextBlock::LineStackingStrategyProperty,
                           x::LineStackingStrategy::BlockLineHeight);
        return own.RestoreOne(tb, &c::TextBlock::LineHeightProperty) &&
               own.RestoreOne(tb, &c::TextBlock::LineStackingStrategyProperty);
    }
    void Update(x::FrameworkElement const& e,
                Config const& cfg,
                FitCache& cache,
                ULONGLONG now) {
        if (!request.Active(now))
            return;
        if (e.IsLoaded() &&
            (e.Name() != (editor ? L"VirtualDesktopCustomNameBlock"
                                 : L"VirtualDesktopNameBlock") ||
             !FindGrid(e))) {
            // A recycled control may leave the target template. Restore owned
            // state on its original apartment and do not touch the new host.
            if (!Restore(e))
                failed = true;
            request.Complete();
            return;
        }
        if (verifyAt) {
            if (now < verifyAt || !e.IsLoaded() ||
                e.Visibility() != x::Visibility::Visible) {
                // A changed name must not wait for the previous readback.
                auto current = editor ? e.try_as<c::TextBox>().Text()
                                      : e.try_as<c::TextBlock>().Text();
                if (MatchText(current)) return;
                verifyAt = 0;
            }
            verifyAt = 0;
            try {
                if (key && result && native && e.IsLoaded() &&
                    e.Visibility() == x::Visibility::Visible) {
                    auto label = e.try_as<c::TextBlock>();
                    auto current =
                        label ? label.Text() : e.try_as<c::TextBox>().Text();
                    if (tv3refine::VerifyCurrent(verifyRevision,
                                                 appliedRevision,
                                                 MatchText(current))) {
                        if (!own.StillOwns(e)) {
                            RestoreLayout(e);
                            failed = true;
                            request.Complete();
                            Wh_Log(
                                L"VERIFY property contested; stopped "
                                L"adjusting target");
                            return;
                        }
                        if (label && !cfg.widthOnly) {
                            const bool trimmed = label.IsTextTrimmed();
                            SyncTooltip(label, cfg, trimmed);
                            const bool shrunk = !result->overflow &&
                                (result->stage == tv3fit::Stage::SingleShrink ||
                                 result->stage == tv3fit::Stage::WrapShrink);
                            if (trimmed && !result->overflow) {
                                Wh_Log(L"VERIFY mismatch: predicted fit was trimmed");
                                if (shrunk) {
                                    if (!trimConfirmation.Confirm(appliedRevision, true, true)) {
                                        verifyAt = now + 100;
                                        return;
                                    }
                                    // One terminal fallback for this exact key. No
                                    // measured/rendered width feedback or retry loop.
                                    Result fallback{tv3fit::Stage::Overflow, key->normal, 1, false, true};
                                    const auto& g = *native;
                                    const double usable = g.height - key->padding.Top - key->padding.Bottom;
                                    if ((cfg.policy.wrap || cfg.policy.wrapShrink) &&
                                        cfg.policy.maxLines > 1 &&
                                        usable + .1 >= 2 * fallback.font * cfg.lineFactor) {
                                        fallback.wrap = true;
                                        fallback.lines = 2;
                                        if (cfg.policy.maxLines > 2 &&
                                            usable + .1 >= 3 * fallback.font * cfg.lineFactor)
                                            fallback.lines = 3;
                                    }
                                    bool applied = false;
                                    try {
                                        applied = ApplyWidth(e, g, cfg, fallback.wrap) &&
                                                  ApplyDisplay(label, g, fallback, cfg);
                                    } catch (...) { /* rollback below */ }
                                    if (!applied) {
                                        RestoreLayout(e);
                                        failed = true;
                                        request.Complete();
                                        return;
                                    }
                                    result = fallback;
                                    ++appliedRevision;
                                    verifyRevision = appliedRevision;
                                    verifyAt = now + 100;
                                    Wh_Log(L"VERIFY terminal legibility fallback");
                                    return;
                                }
                            } else {
                                trimConfirmation.Confirm(appliedRevision, false, false);
                            }
                        }
                        auto grid = FindGrid(e);
                        Wh_Log(
                            L"VERIFY kind=%ls stage=%d font=%.2f "
                            L"actualW=%.2f expectedW=%.2f actualH=%.2f "
                            L"expectedH=%.2f gridW=%.2f left=%.2f "
                            L"nativeLeft=%.2f "
                            L"trimmed=%d span=%d",
                            editor ? L"editor" : L"label",
                            static_cast<int>(result->stage),
                            label ? label.FontSize()
                                  : e.try_as<c::TextBox>().FontSize(),
                            e.ActualWidth(), native->width, e.ActualHeight(),
                            result->wrap ? native->height
                                         : native->singleHeight,
                            grid ? grid.ActualWidth() : 0., e.Margin().Left,
                            originalMargin.Left,
                            label ? static_cast<int>(label.IsTextTrimmed())
                                  : -1,
                            c::Grid::GetColumnSpan(e));
                    }
                }
            } catch (...) {
                Wh_Log(L"VERIFY unavailable");
            }
            // Readback can update tooltip or revert an ineffective shrink once.
            // Never feed label ActualWidth into layout.
        }
        if (failed) {
            request.Complete();
            return;
        }
        if (!e.IsLoaded())
            return;  // unloaded controls are rediscovered on their owner
        // Keep valid cached geometry while hidden. A newly created/hidden control
        // with no usable native grid budget will simply wait for layout.
        auto grid = FindGrid(e);
        if (!grid)
            return;
        auto tb = e.try_as<c::TextBlock>();
        auto ed = e.try_as<c::TextBox>();
        if ((editor && !ed) || (!editor && !tb)) {
            request.Complete();
            return;
        }
        // Exact native card was checked by FindGrid; independent of layout/geometry.
        if (editor)
            ApplyRenameLimit(ed, cfg);
        if (editor && !cfg.editorExpand && !cfg.editorShrink) {
            request.Complete();
            return;
        }
        auto root = e.XamlRoot();
        double dpi = root ? root.RasterizationScale() : 1.;
        tv3refine::Environment current{};
        if (root) {
            auto size = root.Size();
            auto card = m::VisualTreeHelper::GetParent(grid);
            current = {winrt::get_abi(root), winrt::get_abi(grid),
                       winrt::get_abi(card), size.Width,
                       size.Height,          dpi};
        }
        if (have && environment && current.Valid() &&
            !environment->Same(current)) {
            if (recapturedRevision &&
                *recapturedRevision == environmentRevision) {
                request.Complete();
                return;
            }
            if (!envChange.Confirm(*environment, current, now))
                return;
            recapturedRevision = environmentRevision;
            if (!RestoreLayout(e)) {
                failed = true;
                request.Complete();
            }
            return;
        }
        envChange.pending.reset();
        if (have && !Equal(dpi, initialDpi)) {
            if (!RestoreLayout(e)) {
                failed = true;
                request.Complete();
            }
            return;
        }
        if (!native) {
            originalFont = editor ? ed.FontSize() : tb.FontSize();
            originalMargin = e.Margin();
            if (!editor) {
                originalLine = tb.LineHeight();
                originalStack = tb.LineStackingStrategy();
            }
            auto g = GetGeometry(grid, e, cfg, originalMargin,
                                 editor ? cfg.editorExpand : cfg.expand);
            if (!g) {
                if (!geometryUnavailableLogged) {
                    geometryUnavailableLogged = true;
                    try {
                    auto card = m::VisualTreeHelper::GetParent(grid).try_as<x::FrameworkElement>();
                    auto rows = grid.RowDefinitions();
                    const int row = c::Grid::GetRow(e);
                    const double rowHeight = row >= 0 && row < static_cast<int>(rows.Size()) ? rows.GetAt(row).ActualHeight() : -1.;
                    Wh_Log(L"GEOMETRY_WAIT kind=%ls reason=native-unavailable gridW=%.2f gridH=%.2f cardW=%.2f row=%d rowH=%.2f cols=%u visible=%d", editor ? L"editor" : L"label",
                           grid.ActualWidth(), grid.ActualHeight(), card ? card.ActualWidth() : -1., row, rowHeight,
                           static_cast<unsigned>(grid.ColumnDefinitions().Size()), e.Visibility() == x::Visibility::Visible);
                    } catch (...) {
                        Wh_Log(L"GEOMETRY_WAIT reason=native-unavailable; diagnostic unavailable");
                    }
                }
                return;
            }
            // Start immediately on a validated non-Auto cell. For ambiguous
            // Auto layout, retain a second matching sample across a layout turn.
            const bool same = sample && sample->Same(*g);
            if (!tv3eventpolicy::FirstGeometryReady(g->explicitSafe, same, now - sampleAt)) {
                if (!same) { sample = g; sampleAt = now; }
                if (!geometryConfirmLogged) {
                    geometryConfirmLogged = true;
                    Wh_Log(L"GEOMETRY_WAIT kind=%ls reason=auto-confirm", editor ? L"editor" : L"label");
                }
                return;
            }
            native = g;
            have = true;
            initialDpi = dpi;
            if (current.Valid())
                environment = current;
        }
        auto const& g = *native;
        double normal = !editor && cfg.normal > 0 ? cfg.normal : originalFont;
        if (!std::isfinite(normal) || normal <= 0)
            normal = 12;
        normal = std::min(normal, 72.);
        const bool oversized =
            (editor ? ed.Text().size() : tb.Text().size()) > tv3refine::maxText;
        if (oversized || (!editor && cfg.widthOnly))
            normal = originalFont;
        // Explicit oversized fonts must not clip the native title row. No extra
        // height test for original font (preserves the accepted visual baseline).
        if (!editor && cfg.normal > 0 && !Equal(normal, originalFont) &&
            !oversized) {
            NativeMeasure measure(tb, g.width, g.height, g.singleHeight,
                                  cfg.lineFactor);
            measure.nativeLine = originalLine;
            measure.nativeStack = originalStack;
            if (!measure.SingleHeightFits(normal))
                normal = originalFont;
        }
        auto next = editor ? MakeKey(ed, g, normal) : MakeKey(tb, g, normal);
        if (!editor)
            next.bounds = static_cast<int>(tb.TextLineBounds());
        if (key && key->Same(next)) {
            if (!own.StillOwns(e)) {
                RestoreLayout(e);
                failed = true;
                Wh_Log(L"REUSE property contested; native/external change; stopped adjusting target");
            }
            request.Complete();
            return;
        }  // no layout writes or adaptive fit for unchanged names
        auto p = cfg.policy;
        if (editor) {
            p.wrap = p.wrapShrink = false;
            p.maxLines = 1;
            p.singleShrink = cfg.editorShrink;
            p.singlePercent = cfg.editorPercent;
        }
        auto cached = cache.Find(next);
        bool hit = static_cast<bool>(cached);
        if (!editor && cfg.widthOnly)
            result =
                Result{tv3fit::Stage::Normal, originalFont, 1, false, false};
        else if (oversized)
            result =
                Result{tv3fit::Stage::Overflow, originalFont, 1, false, true};
        else if (cached)
            result = *cached;
        else if (editor && !cfg.editorShrink)
            result =
                Result{tv3fit::Stage::Normal, originalFont, 1, false, false};
        else if (editor) {
            NativeMeasure probe(ed, g.width, g.height, g.singleHeight,
                                cfg.lineFactor);
            result = tv3fit::Choose(normal, p, [&](double z, int n, bool w) {
                return probe.Fits(z, n, w);
            });
        } else {
            NativeMeasure probe(tb, g.width, g.height, g.singleHeight,
                                cfg.lineFactor);
            probe.nativeLine = originalLine;
            probe.nativeStack = originalStack;
            probe.enforceSingleHeight =
                cfg.normal > 0 && !Equal(normal, originalFont);
            result = tv3fit::Choose(normal, p, [&](double z, int n, bool w) {
                return probe.Fits(z, n, w);
            });
        }
        if (!result) {
            request.Complete();
            return;
        }
        // Do not force a clipped second line for a normal-size overflow.
        // The native row stays fixed even if the name is arbitrarily long.
        if (!hit && result->overflow && result->wrap) {
            const double usable =
                g.height - next.padding.Top - next.padding.Bottom;
            if (usable + .1 < 2 * result->font * cfg.lineFactor) {
                result->wrap = false;
                result->lines = 1;
            } else if (result->lines > 2 && usable + .1 < result->lines *
                                                              result->font *
                                                              cfg.lineFactor)
                result->lines = 2;
        }
        if (!hit)
            cache.Put(next, *result);
        // All required writes must succeed. Do not fight a binding or external writer.
        bool ok = ApplyWidth(e, g, cfg, result->wrap);
        if (ok && editor && cfg.editorShrink) {
            if (Equal(result->font, originalFont)) {
                ok = own.RestoreOne(ed, &c::Control::FontSizeProperty) &&
                     Equal(ed.FontSize(), result->font);
            } else
                ok = own.Put(ed, &c::Control::FontSizeProperty, result->font);
        }
        if (ok && !editor && !cfg.widthOnly)
            ok = ApplyDisplay(tb, g, *result, cfg);
        if (!ok) {
            RestoreLayout(e);
            failed = true;
            request.Complete();
            Wh_Log(L"FIT skipped: owned property conflict");
            return;
        }
        const bool firstFit = !key;
        key = std::move(next);
        ++appliedRevision;
        if (firstFit) Wh_Log(L"FIRST_FIT kind=%ls elapsed_ms=%llu", editor ? L"editor" : L"label", GetTickCount64() - firstFitStart);
        if (!editor && !cfg.widthOnly)
            SyncTooltip(tb, cfg, result->overflow);
        {
            Wh_Log(
                L"FIT %ls stage=%d normal=%.2f font=%.2f chars=%u "
                L"lines=%d width=%.2f cell=%.2f row=%.2f singleH=%.2f "
                L"wrapH=%.2f span=%d/%d left=%.2f nativeLeft=%.2f right=%.2f "
                L"overflow=%d cache=%d",
                editor ? L"editor" : L"label", static_cast<int>(result->stage),
                normal, result->font, static_cast<unsigned>(key->textLength),
                result->lines, g.width, g.cell, g.row, g.singleHeight, g.height,
                g.originalSpan, g.span, g.left, originalMargin.Left, g.right,
                result->overflow, hit);
            verifyRevision = appliedRevision;
            verifyAt = now + 100;
            request.Start(now);
        }
    }
};
