struct Config {
    bool expand, autoReserve, explicitWidth, editorExpand, editorShrink,
        tooltip, nativeLeft, widthOnly;
    bool extendRenameLimit;
    bool scrollAnywhere;
    int renameLimit;
    double percent, left, gap, reserve, normal, lineFactor, heightCap,
        editorPercent;
    Policy policy;
};
static int Read(PCWSTR key, int low, int high) {
    return std::clamp(Wh_GetIntSetting(key), low, high);
}
// Decimal settings accept both Portuguese comma and English dot, without
// depending on the Explorer process locale. Invalid input uses its default.
static double Decimal(PCWSTR key, double fallback, double low, double high) {
    auto raw = WindhawkUtils::StringSetting::make(key);
    return tv3refine::Decimal(raw.get(), fallback, low, high);
}
static Config ReadConfig() {
    Config a{};
    a.expand = Wh_GetIntSetting(L"general.ExpandWidth") != 0;
    a.autoReserve = Wh_GetIntSetting(L"general.AutoReserve") != 0;
    a.explicitWidth = Wh_GetIntSetting(L"general.ExplicitWidth") != 0;
    a.percent = Read(L"general.WidthPercent", 25, 100) / 100.;
    a.nativeLeft = Wh_GetIntSetting(L"general.PreserveNativeLeft") != 0;
    a.left = Read(L"general.LeftMargin", 0, 24);
    a.gap = Read(L"general.RightGap", 0, 16);
    a.reserve = Read(L"general.CloseReserve", 16, 80);
    a.normal = Decimal(L"text.NormalFont", 0, 0, 32);
    if (a.normal > 0)
        a.normal = std::max(8., a.normal);
    a.policy.singleShrink = Wh_GetIntSetting(L"text.SingleShrink") != 0;
    a.policy.wrap = Wh_GetIntSetting(L"text.Wrap") != 0;
    a.policy.wrapShrink = Wh_GetIntSetting(L"text.WrapShrink") != 0;
    a.policy.singlePercent = Decimal(L"text.SingleReduction", 10, 0, 40);
    a.policy.wrapPercent = Decimal(L"text.WrapReduction", 15, 0, 40);
    a.policy.minimum = Decimal(L"text.MinFont", 11, 6, 32);
    a.policy.step = Decimal(L"text.Step", .25, .25, 2);
    a.policy.maxLines = Read(L"text.MaxLines", 1, 3);
    a.lineFactor = Read(L"text.LineHeightPercent", 100, 160) / 100.;
    a.heightCap = Read(L"text.HeightCap", 0, 96);
    a.tooltip = Wh_GetIntSetting(L"text.Tooltip") != 0;
    a.editorExpand = Wh_GetIntSetting(L"editor.Expand") != 0;
    a.editorShrink = Wh_GetIntSetting(L"editor.Shrink") != 0;
    a.extendRenameLimit = Wh_GetIntSetting(L"editor.ExtendLimit") != 0;
    a.renameLimit = Read(L"editor.NameLimit", 0, 4096);
    a.editorPercent = Decimal(L"editor.Reduction", 12.5, 0, 40);
    a.scrollAnywhere = Wh_GetIntSetting(L"navigation.ScrollAnywhere") != 0;
    auto mode = tv3fit::Profile::Adaptive;
    auto profile = WindhawkUtils::StringSetting::make(L"profile");
    {
        if (wcscmp(profile.get(), L"readability") == 0)
            mode = tv3fit::Profile::Readability;
        else if (wcscmp(profile.get(), L"single") == 0)
            mode = tv3fit::Profile::SingleLine;
        else if (wcscmp(profile.get(), L"wrap") == 0)
            mode = tv3fit::Profile::WrapOriginal;
        else if (wcscmp(profile.get(), L"width") == 0)
            mode = tv3fit::Profile::WidthOnly;
        else if (wcscmp(profile.get(), L"custom") == 0)
            mode = tv3fit::Profile::Custom;
    }
    a.widthOnly = mode == tv3fit::Profile::WidthOnly;
    if (a.widthOnly)
        a.normal = 0.;
    a.policy = tv3fit::ProfilePolicy(mode, a.policy,
                                     Wh_GetIntSetting(L"customLimits") != 0);
    if (mode != tv3fit::Profile::Custom) {
        a.expand = true;
        a.percent = 1.;
    }
    return a;
}
