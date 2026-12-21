// Detached native XAML TextBlock, one per calculation, never added to visual tree.
// Unlimited MaxLines and height allow measurement of the whole string, not ellipsis.
struct NativeMeasure {
    c::TextBlock probe;
    double width, height, singleHeight, factor, nativeLine = 0;
    x::LineStackingStrategy nativeStack = x::LineStackingStrategy::MaxHeight;
    NativeMeasure(c::TextBlock const& from,
                  double w,
                  double h,
                  double sh,
                  double line)
        : width(w), height(h), singleHeight(sh), factor(line) {
        nativeLine = from.LineHeight();
        nativeStack = from.LineStackingStrategy();
        probe.FontFamily(from.FontFamily());
        probe.FontWeight(from.FontWeight());
        probe.FontStyle(from.FontStyle());
        probe.FontStretch(from.FontStretch());
        probe.CharacterSpacing(from.CharacterSpacing());
        probe.Language(from.Language());
        probe.FlowDirection(from.FlowDirection());
        probe.IsTextScaleFactorEnabled(from.IsTextScaleFactorEnabled());
        probe.Padding(from.Padding());
        probe.TextLineBounds(from.TextLineBounds());
        Init(from.Text());
    }
    NativeMeasure(c::TextBox const& from,
                  double w,
                  double h,
                  double sh,
                  double line)
        : width(w), height(h), singleHeight(sh), factor(line) {
        probe.FontFamily(from.FontFamily());
        probe.FontWeight(from.FontWeight());
        probe.FontStyle(from.FontStyle());
        probe.FontStretch(from.FontStretch());
        probe.CharacterSpacing(from.CharacterSpacing());
        probe.Language(from.Language());
        probe.FlowDirection(from.FlowDirection());
        probe.IsTextScaleFactorEnabled(from.IsTextScaleFactorEnabled());
        auto padding = from.Padding();
        padding.Right +=
            2.;  // caret allowance; template viewport still requires Windows validation
        probe.Padding(padding);
        Init(from.Text());
    }
    void Init(winrt::hstring const& text) {
        probe.Text(text);
        probe.TextTrimming(x::TextTrimming::None);
        probe.MaxLines(0);
        probe.LineStackingStrategy(x::LineStackingStrategy::BlockLineHeight);
    }
    bool enforceSingleHeight = false;
    bool Fits(double font, int lines, bool wrap) {
        const double lh = font * factor;
        probe.FontSize(font);
        probe.LineHeight(wrap ? lh : nativeLine);
        probe.LineStackingStrategy(
            wrap ? x::LineStackingStrategy::BlockLineHeight : nativeStack);
        probe.TextWrapping(wrap ? x::TextWrapping::Wrap
                                : x::TextWrapping::NoWrap);
        const float inf = std::numeric_limits<float>::infinity();
        probe.Measure(f::Size{wrap ? static_cast<float>(width) : inf, inf});
        auto d = probe.DesiredSize();
        auto padding = probe.Padding();
        // Full natural height, plus line-count budget, independently of the visible MaxLines.
        const double lineLimit = lh * lines + padding.Top + padding.Bottom;
        const bool fits = tv3fit::MeasuredFits(d.Width, d.Height, width, height,
                                               lineLimit, wrap);
        return fits &&
               (wrap || !enforceSingleHeight || d.Height <= singleHeight + .1);
    }
    bool SingleHeightFits(double font) {
        probe.FontSize(font);
        probe.LineHeight(nativeLine);
        probe.LineStackingStrategy(nativeStack);
        probe.TextWrapping(x::TextWrapping::NoWrap);
        const float inf = std::numeric_limits<float>::infinity();
        probe.Measure(f::Size{inf, inf});
        const auto d = probe.DesiredSize();
        return std::isfinite(d.Height) && d.Height <= singleHeight + .1;
    }
};
