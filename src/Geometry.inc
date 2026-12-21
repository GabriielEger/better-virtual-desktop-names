static constexpr double eps = .25;
static bool Near(double a, double b) {
    return (std::isnan(a) && std::isnan(b)) || a == b ||
           (std::isfinite(a) && std::isfinite(b) && std::abs(a - b) < eps);
}
static double Q(double a) {
    return std::floor(a * 4.) / 4.;
}
static c::Grid FindGrid(x::FrameworkElement const& element) {
    auto grid = m::VisualTreeHelper::GetParent(element).try_as<c::Grid>();
    if (!grid || grid.Name() != L"MainGrid")
        return nullptr;
    auto card = m::VisualTreeHelper::GetParent(grid);
    if (!card || winrt::get_class_name(card) !=
                     L"WindowsInternal.ComposableShell.Experiences.Switcher."
                     L"VirtualDesktopElementThemed")
        return nullptr;
    return grid;
}
struct Geometry {
    double width, height, singleHeight, reserve, left, right, cell, row;
    int span, originalSpan;
    bool explicitSafe;
    bool Same(Geometry const& o) const {
        return Near(width, o.width) && Near(height, o.height) &&
               Near(singleHeight, o.singleHeight) && Near(left, o.left) &&
               Near(right, o.right) && Near(cell, o.cell) && Near(row, o.row) &&
               span == o.span && originalSpan == o.originalSpan &&
               explicitSafe == o.explicitSafe;
    }
};
// Only called before any writes to this control. Cell/row geometry must be
// sampled from the native layout, not from the fitted text's ActualWidth.
static std::optional<Geometry> GetGeometry(c::Grid const& grid,
                                           x::FrameworkElement const& e,
                                           Config const& cfg,
                                           x::Thickness const& margin,
                                           bool expand) {
    double gw = grid.ActualWidth();
    if (!std::isfinite(gw) || gw < 4)
        return {};
    auto card =
        m::VisualTreeHelper::GetParent(grid).try_as<x::FrameworkElement>();
    if (!card || !std::isfinite(card.ActualWidth()) || card.ActualWidth() < 4)
        return {};
    gw = std::min(gw, card.ActualWidth());
    auto cols = grid.ColumnDefinitions();
    int count = static_cast<int>(cols.Size());
    int col = c::Grid::GetColumn(e),
        span = std::max(1, c::Grid::GetColumnSpan(e));
    if (col < 0 || count > 64 || (count && col >= count))
        return {};
    const int originalSpan = span;
    if (expand && (margin.Left < 0 || margin.Right < 0 || margin.Top < 0 ||
                   margin.Bottom < 0 ||
                   e.FlowDirection() != x::FlowDirection::LeftToRight))
        return {};  // unsupported coordinate system: leave native layout untouched
    bool explicitSafe = count > 0;
    for (int i = col; i < count && i - col < span; ++i)
        if (cols.GetAt(i).Width().GridUnitType == x::GridUnitType::Auto)
            explicitSafe = false;  // fall back to stretch in Auto cells

    int row = c::Grid::GetRow(e);
    // Do not cross a sibling in the title row, including a hidden close button.
    // An Auto column is not a fixed budget and must not be added to the span.
    if (expand && count > 1 && span <= count - col &&
        c::Grid::GetRowSpan(e) == 1) {
        unsigned long long blocked = 0;
        bool originalAuto = false;
        for (int i = 0; i < count; ++i)
            if (cols.GetAt(i).Width().GridUnitType == x::GridUnitType::Auto) {
                blocked |= 1ULL << i;
                if (i >= col && i - col < span)
                    originalAuto = true;
            }
        for (int i = 0, n = m::VisualTreeHelper::GetChildrenCount(grid);
             i < n && i < 64; ++i) {
            auto child = m::VisualTreeHelper::GetChild(grid, i)
                             .try_as<x::FrameworkElement>();
            if (!child || child == e)
                continue;
            auto name = child.Name();
            if (name == L"VirtualDesktopNameBlock" ||
                name == L"VirtualDesktopCustomNameBlock")
                continue;
            int cr = c::Grid::GetRow(child),
                rs = std::max(1, c::Grid::GetRowSpan(child));
            if (row < cr || row - cr >= rs)
                continue;
            int cc = c::Grid::GetColumn(child),
                cs = std::max(1, c::Grid::GetColumnSpan(child));
            for (int j = 0; j < count; ++j)
                if (j >= cc && j - cc < cs)
                    blocked |= 1ULL << j;
        }
        if (!originalAuto && m::VisualTreeHelper::GetChildrenCount(grid) <= 64)
            span = tv3stable::ExtendSpan(col, span, count, blocked);
    }
    double cell = gw, cellStart = 0;
    if (count) {
        cell = 0;
        for (int i = 0; i < count; ++i) {
            double w = cols.GetAt(i).ActualWidth();
            if (!std::isfinite(w) || w < 0)
                return {};
            if (i < col)
                cellStart += w;
            else if (i - col < span)
                cell += w;
        }
        cell = std::min(cell, gw - cellStart);
    }
    // The thumbnail is an independent sibling; cap the full-row budget by
    // its allocated width plus native margins when available. Never edit it.
    double reserve = cfg.reserve;
    bool separateClose = false;
    std::optional<double> closeLeft;
    for (int i = 0, n = m::VisualTreeHelper::GetChildrenCount(grid);
         i < n && i < 64; ++i) {
        auto child = m::VisualTreeHelper::GetChild(grid, i)
                         .try_as<x::FrameworkElement>();
        if (!child)
            continue;
        auto name = child.Name();
        auto cm = child.Margin();
        if (name == L"ThumbnailButtonElement" &&
            c::Grid::GetColumn(child) == 0 &&
            (!count || c::Grid::GetColumnSpan(child) >= count)) {
            double tw = child.ActualWidth() + std::max(0., cm.Left) +
                        std::max(0., cm.Right);
            if (std::isfinite(tw) && tw > 4 && tw < gw)
                cell = std::min(cell, tw - cellStart);
        }
        if (name == L"VirtualDesktopElementCloseButton") {
            int cc = c::Grid::GetColumn(child),
                cs = std::max(1, c::Grid::GetColumnSpan(child));
            separateClose = count > 1 && (cc >= col + span || cc + cs <= col);
            if (cfg.autoReserve) {
                // Bounds can cross column edges with a template/transform. Use
                // only a finite, visible, right-side rectangle; retain native
                // reserve when this measurement is unavailable (e.g. hover).
                try {
                    if (child.Visibility() == x::Visibility::Visible &&
                        child.ActualWidth() > 0 && child.ActualHeight() > 0) {
                        auto bounds =
                            child.TransformToVisual(grid).TransformBounds(
                                f::Rect{
                                    0, 0,
                                    static_cast<float>(child.ActualWidth()),
                                    static_cast<float>(child.ActualHeight())});
                        if (std::isfinite(bounds.X) &&
                            std::isfinite(bounds.Width) && bounds.Width > 0 &&
                            bounds.X > cellStart + 4 && bounds.X < gw)
                            closeLeft = bounds.X;
                    }
                } catch (...) { /* column reservation remains the fallback */
                }
                double bw = std::max(child.ActualWidth(), child.MinWidth());
                if (std::isfinite(child.Width()))
                    bw = std::max(bw, child.Width());
                bw += std::max(0., cm.Left) + std::max(0., cm.Right);
                if (std::isfinite(bw) && bw > 0 && bw < gw / 2)
                    reserve = std::max(reserve, bw);
            }
        }
    }
    if (!separateClose && expand && closeLeft)
        reserve = std::max(reserve, cellStart + cell - *closeLeft);
    if (separateClose) {
        if (expand && closeLeft)
            cell = std::min(cell, *closeLeft - cellStart);
        // Separate columns already reserve their allocated width. If the close
        // column collapsed while not hovered, keep the remaining reserve.
        reserve = std::max(0., reserve - std::max(0., gw - cellStart - cell));
    }
    auto rows = grid.RowDefinitions();
    double h = grid.ActualHeight();
    if (row < 0 || row >= static_cast<int>(rows.Size()))
        return {};  // refuse unknown title row
    h = rows.GetAt(row).ActualHeight();
    double left =
        tv3stable::LeftMargin(margin.Left, cfg.left, expand, cfg.nativeLeft);
    double right = expand ? reserve + cfg.gap : std::max(0., margin.Right);
    auto b = tv3stable::Slot(
        cell, h, std::max(0., left), right, std::max(0., margin.Top),
        std::max(0., margin.Bottom), expand ? cfg.percent : 1., cfg.heightCap);
    if (!b)
        return {};
    double width = b->width;
    if (!expand) {
        if (std::isfinite(e.MaxWidth()))
            width = std::min(width, e.MaxWidth());
        if (std::isfinite(e.Width()))
            width = std::min(width, e.Width());
    }
    double singleHeight = b->height;
    // Wrapping may use the native row's vertical padding, without growing the row.
    double height = cfg.heightCap > 0 ? std::min(h, cfg.heightCap) : h;
    if (std::isfinite(e.MaxHeight())) {
        height = std::min(height, e.MaxHeight());
        singleHeight = std::min(singleHeight, e.MaxHeight());
    }
    if (std::isfinite(e.Height())) {
        height = std::min(height, e.Height());
        singleHeight = std::min(singleHeight, e.Height());
    }
    if (width < 4 || singleHeight < 4 || height < 4)
        return {};
    return Geometry{Q(width), Q(height),    Q(singleHeight), Q(reserve),
                    left,     right,        Q(cell),         Q(h),
                    span,     originalSpan, explicitSafe};
}
