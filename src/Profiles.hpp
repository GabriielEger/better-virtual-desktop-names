#ifndef TV3_PROFILES_HPP
#define TV3_PROFILES_HPP
namespace tv3fit {
enum class Profile {
    Adaptive,
    Readability,
    SingleLine,
    WrapOriginal,
    WidthOnly,
    Custom
};
inline Policy ProfilePolicy(Profile mode, Policy p, bool customLimits) {
    if (mode == Profile::Custom)
        return p;
    p.singleShrink = mode == Profile::Adaptive || mode == Profile::SingleLine;
    p.wrap = mode == Profile::Adaptive || mode == Profile::Readability ||
             mode == Profile::WrapOriginal;
    p.wrapShrink = mode == Profile::Adaptive || mode == Profile::Readability;
    if (!customLimits) {
        p.singlePercent = 10.;
        p.wrapPercent = mode == Profile::Readability ? 10. : 15.;
        p.minimum = 11.;
    }
    return p;
}
}  // namespace tv3fit
#endif
