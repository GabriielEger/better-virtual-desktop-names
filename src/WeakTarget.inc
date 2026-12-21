// A tracked element must have a releasable weak reference. Never retain a
// strong UI object. Resolve on the owner only; dead apartment records are
// deliberately not destroyed off-thread.
struct WeakTarget {
    using Ref = winrt::impl::IWeakReference;
    winrt::com_ptr<Ref> direct;
    winrt::agile_ref<Ref> marshaled;
    explicit WeakTarget(x::FrameworkElement const& e) {
        auto source = e.try_as<winrt::impl::IWeakReferenceSource>();
        if (!source)
            throw winrt::hresult_no_interface();
        winrt::check_hresult(source->GetWeakReference(direct.put()));
        if (!direct)
            throw winrt::hresult_no_interface();
        if (!AgileAbi(direct.get())) {
            // Marshaling can fail for an apartment-bound implementation. In
            // that case construction fails on the owner before any UI writes.
            marshaled = winrt::agile_ref<Ref>{direct};
            if (!marshaled)
                throw winrt::hresult_no_interface();
            direct = nullptr;
        }
    }
    x::FrameworkElement get() const {
        auto ref = direct ? direct : marshaled.get();
        // A disconnected marshal is not evidence of an expired UI object.
        if (!ref)
            throw winrt::hresult_no_interface();
        void* value = nullptr;
        auto hr = ref->Resolve(winrt::guid_of<x::FrameworkElement>(), &value);
        x::FrameworkElement result{value, winrt::take_ownership_from_abi};
        winrt::check_hresult(hr);
        return result;
    }
};
