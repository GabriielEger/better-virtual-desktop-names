// Tests actual WeakTarget.inc with simulated COM projection. No Windows ABI claim.
#include <cassert>
#include <memory>
#include <stdexcept>
#include <iostream>
namespace winrt {
struct hresult_no_interface : std::runtime_error { hresult_no_interface():std::runtime_error("no interface"){} };
inline void check_hresult(int hr){if(hr<0)throw std::runtime_error("HRESULT");}
struct ownership_t{}; constexpr ownership_t take_ownership_from_abi{};
template<class T> int guid_of(){return 1;}
template<class T> struct com_ptr {
    T* ptr=nullptr;
    T** put(){ptr=nullptr;return &ptr;}
    T* get() const{return ptr;}
    T* operator->()const{return ptr;}
    explicit operator bool()const{return ptr!=nullptr;}
    com_ptr& operator=(std::nullptr_t){ptr=nullptr;return *this;}
};
namespace impl {
struct IWeakReference {
    bool agile=true,expired=false,marshalAllowed=true,disconnected=false;int hr=0;
    int Resolve(int,void** p){*p=(!expired&&hr>=0)?this:nullptr;return hr;}
};
struct IWeakReferenceSource {
    IWeakReference* ref=nullptr;int hr=0;
    int GetWeakReference(IWeakReference** out){*out=hr>=0?ref:nullptr;return hr;}
};
}
template<class T> struct agile_ref {
    com_ptr<T> ptr;
    agile_ref()=default;
    explicit agile_ref(com_ptr<T> const& v):ptr(v){if(!v->marshalAllowed)throw std::runtime_error("marshal");}
    explicit operator bool()const{return bool(ptr);}
    com_ptr<T> get()const{return ptr->disconnected?com_ptr<T>{}:ptr;}
};
}
namespace x {
struct FrameworkElement {
    void* target=nullptr;winrt::impl::IWeakReferenceSource* source=nullptr;
    FrameworkElement()=default;
    FrameworkElement(void* p,winrt::ownership_t):target(p){}
    template<class T> winrt::com_ptr<T> try_as()const{return {source};}
    explicit operator bool()const{return target!=nullptr;}
};
}
bool AgileAbi(void* p){return static_cast<winrt::impl::IWeakReference*>(p)->agile;}
#include "../src/WeakTarget.inc"
int main(){
    winrt::impl::IWeakReference r;
    winrt::impl::IWeakReferenceSource s{&r};x::FrameworkElement e;e.source=&s;
    {WeakTarget w(e);assert(w.direct&&!w.marshaled&&w.get());r.expired=true;assert(!w.get());r.expired=false;}
    r.agile=false;
    {WeakTarget w(e);assert(!w.direct&&w.marshaled&&w.get());r.expired=true;assert(!w.get());r.expired=false;r.disconnected=true;try{(void)w.get();assert(false);}catch(std::runtime_error const&){}r.disconnected=false;r.hr=-1;try{(void)w.get();assert(false);}catch(std::runtime_error const&){}r.hr=0;}
    r.marshalAllowed=false;try{WeakTarget w(e);assert(false);}catch(std::runtime_error const&){}
    r.marshalAllowed=true;e.source=nullptr;try{WeakTarget w(e);assert(false);}catch(std::runtime_error const&){}
    e.source=&s;s.ref=nullptr;try{WeakTarget w(e);assert(false);}catch(std::runtime_error const&){}
    s.ref=&r;s.hr=-1;try{WeakTarget w(e);assert(false);}catch(std::runtime_error const&){}
    std::cout<<"PASS weak-target adapter mock: direct, marshaled, expired, disconnected, failing resolution and unsupported weak source\n";
}
