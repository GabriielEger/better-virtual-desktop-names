// Own the input cap separately from layout. No new hooks, callbacks or text writes.
struct RenameLimit {
    Ownership own;
    bool attempted = false;
    int original = 0;
    unsigned attempts = 0;
    void Apply(c::TextBox const& ed, Config const& cfg) noexcept {
        if (!cfg.extendRenameLimit || attempted || attempts >= 2)
            return;
        ++attempts;
        attempted = true;
        try {
            const int native = ed.MaxLength();
            original = native;
            const int requested = tv3rename::Extend(native, cfg.renameLimit);
            bool ok = true;
            if (requested != native)
                ok = own.Put(ed, &c::TextBox::MaxLengthProperty, requested);
            const int effective = ed.MaxLength();
            Wh_Log(
                L"RENAME_LIMIT native=%d requested=%d effective=%d "
                L"status=%ls",
                native, requested, effective,
                !ok || effective != requested ? L"blocked"
                : requested == native         ? L"unchanged"
                                              : L"applied");
        } catch (...) {
            if (own.Restore(ed))
                attempted = false;
            Wh_Log(L"RENAME_LIMIT unavailable");
        }
    }
    bool Restore(x::FrameworkElement const& e) noexcept {
        try {
            if (!own.saved.empty() && own.StillOwns(e)) {
                auto ed = e.try_as<c::TextBox>();
                if (ed && !tv3refine::SafeRestoreLimit(
                              original, ed.Text().size(),
                              ed.IsLoaded() && ed.FocusState() !=
                                                   x::FocusState::Unfocused)) {
                    Wh_Log(
                        L"RENAME_LIMIT restore deferred: active long "
                        L"input");
                    return false;
                }
            }
        } catch (...) {
            return false;
        }
        if (!own.Restore(e))
            return false;
        attempted = false;
        attempts = 0;
        return true;
    }
};
