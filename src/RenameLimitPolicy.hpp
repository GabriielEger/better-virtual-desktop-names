// Pure, extension-only policy. 0 is the XAML unlimited sentinel.
namespace tv3rename {
constexpr int Extend(int native, int requested) noexcept {
    if (native <= 0 || requested < 0 || requested > 4096)
        return native;
    return requested == 0 || requested > native ? requested : native;
}
}  // namespace tv3rename
