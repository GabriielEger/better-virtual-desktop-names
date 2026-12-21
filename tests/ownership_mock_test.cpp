// Executes the actual Ownership.inc and RenameLimit.inc with value-based XAML mocks.
#include "../src/HardeningPolicy.hpp"
#include "../src/RefinementPolicy.hpp"
#include "../src/RenameLimitPolicy.hpp"
#include <algorithm>
#include <any>
#include <cassert>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#define __uuidof(x) 0
#define SUCCEEDED(x) ((x)>=0)
struct IAgileObject { void Release(){} };
struct IUnknown { int QueryInterface(int,void**) {return -1;} };
template<class... T> void Wh_Log(T...) {}
namespace f {using IInspectable=std::shared_ptr<std::any>;}
namespace winrt {
using hstring=std::wstring;
template<class T> f::IInspectable box_value(T const& value){return std::make_shared<std::any>(value);}
template<class T> T unbox_value(f::IInspectable const& value){if(!value)throw std::bad_any_cast{};return std::any_cast<T>(*value);}
}
namespace x {
struct Thickness{double Left{},Top{},Right{},Bottom{};};
struct DependencyProperty{int id{};static f::IInspectable UnsetValue(){static auto v=winrt::box_value(std::string("unset"));return v;}};
enum class FocusState {Unfocused,Keyboard};
struct State{
    std::map<int,f::IInspectable> local,defaults;
    bool binding=false,loaded=true,focused=true;
    int writes=0,failBefore=0,failAfter=0;
    winrt::hstring text=L"a long desktop name";
};
class FrameworkElement{
public:
    std::shared_ptr<State> s;
    FrameworkElement():s(std::make_shared<State>()){}
    explicit FrameworkElement(std::shared_ptr<State> v):s(std::move(v)){}
    explicit operator bool()const{return bool(s);}
    bool GetBindingExpression(DependencyProperty)const{return s->binding;}
    f::IInspectable ReadLocalValue(DependencyProperty p)const{auto i=s->local.find(p.id);return i==s->local.end()?DependencyProperty::UnsetValue():i->second;}
    f::IInspectable GetValue(DependencyProperty p)const{auto v=ReadLocalValue(p);if(v!=DependencyProperty::UnsetValue())return v;auto i=s->defaults.find(p.id);return i==s->defaults.end()?nullptr:i->second;}
    void SetValue(DependencyProperty p,f::IInspectable const& v)const{if(s->failBefore){--s->failBefore;throw std::runtime_error("before");}++s->writes;s->local[p.id]=v;if(s->failAfter){--s->failAfter;throw std::runtime_error("after");}}
    void ClearValue(DependencyProperty p)const{if(s->failBefore){--s->failBefore;throw std::runtime_error("before");}++s->writes;s->local.erase(p.id);if(s->failAfter){--s->failAfter;throw std::runtime_error("after");}}
    template<class T>T try_as()const{return T(s);}
    bool IsLoaded()const{return s->loaded;}
};
}
namespace c {
struct ToolTipService{static x::DependencyProperty ToolTipProperty(){return {2};}};
struct TextBox:x::FrameworkElement{
    using FrameworkElement::FrameworkElement;
    static x::DependencyProperty MaxLengthProperty(){return {3};}
    int MaxLength()const{return winrt::unbox_value<int>(GetValue(MaxLengthProperty()));}
    winrt::hstring Text()const{return s->text;}
    x::FocusState FocusState()const{return s->focused?x::FocusState::Keyboard:x::FocusState::Unfocused;}
};
}
struct Config{bool extendRenameLimit=true;int renameLimit=256;};
#include "../src/Ownership.inc"
#include "../src/RenameLimit.inc"
static x::DependencyProperty Width(){return {1};}
int main(){
    assert(AgileAbi(nullptr));
    x::FrameworkElement e;auto p=Width();e.s->defaults[1]=winrt::box_value(10.);
    Ownership o;
    assert(o.Put(e,&Width,10.)&&o.saved.empty()&&e.s->writes==0);
    assert(o.Put(e,&Width,12.)&&o.saved.size()==1&&o.StillOwns(e));
    assert(o.Put(e,&Width,14.)&&o.saved.size()==1&&o.Restore(e));
    assert(e.ReadLocalValue(p)==x::DependencyProperty::UnsetValue()&&winrt::unbox_value<double>(e.GetValue(p))==10.);
    e.SetValue(p,winrt::box_value(11.));assert(o.Put(e,&Width,15.)&&o.Restore(e));assert(winrt::unbox_value<double>(e.GetValue(p))==11.);
    assert(o.Put(e,&Width,16.));e.SetValue(p,winrt::box_value(20.));assert(!o.StillOwns(e)&&o.Restore(e));assert(winrt::unbox_value<double>(e.GetValue(p))==20.);
    assert(o.Put(e,&Width,21.));e.s->binding=true;
    assert(!o.Put(e,&Width,21.));e.s->binding=false;
    assert(o.Restore(e)&&winrt::unbox_value<double>(e.GetValue(p))==21.);
    e.SetValue(p,winrt::box_value(20.));
    e.s->binding=true;assert(!o.Put(e,&Width,21.)&&o.saved.empty());assert(o.Put(e,&Width,20.));e.s->binding=false;
    e.SetValue(p,winrt::box_value(std::wstring(L"unknown")));assert(!o.Put(e,&Width,21.)&&o.saved.empty());e.SetValue(p,winrt::box_value(20.));
    e.s->failBefore=1;try{(void)o.Put(e,&Width,21.);assert(false);}catch(std::runtime_error const&){}assert(o.saved.empty()&&winrt::unbox_value<double>(e.GetValue(p))==20.);
    e.s->failAfter=1;try{(void)o.Put(e,&Width,21.);assert(false);}catch(std::runtime_error const&){}assert(o.saved.size()==1&&o.Restore(e));assert(winrt::unbox_value<double>(e.GetValue(p))==20.);
    assert(o.Put(e,&Width,22.));e.s->failBefore=1;assert(!o.Restore(e)&&o.saved.size()==1);assert(o.Restore(e)&&o.saved.empty());
    assert(o.Put(e,&Width,23.));e.s->failAfter=1;assert(!o.Restore(e));assert(o.Restore(e)&&o.saved.empty());assert(winrt::unbox_value<double>(e.GetValue(p))==20.);
    auto tip=c::ToolTipService::ToolTipProperty();e.SetValue(tip,nullptr);assert(o.Put(e,&c::ToolTipService::ToolTipProperty,winrt::hstring(L"name")));assert(o.Restore(e)&&!e.GetValue(tip));
    c::TextBox ed;ed.s->defaults[3]=winrt::box_value(5);auto text=ed.Text();RenameLimit r;Config config;
    r.Apply(ed,config);assert(ed.MaxLength()==256&&ed.Text()==text);assert(!r.Restore(ed)&&ed.MaxLength()==256&&ed.Text()==text);
    ed.s->focused=false;assert(r.Restore(ed)&&ed.MaxLength()==5&&ed.Text()==text);
    ed.s->failBefore=1;r.Apply(ed,config);assert(ed.MaxLength()==5);r.Apply(ed,config);assert(ed.MaxLength()==256);assert(r.Restore(ed));
    config.extendRenameLimit=false;r.Apply(ed,config);assert(ed.MaxLength()==5);
    std::cout<<"PASS ownership/rename adapter mock: conditional restore, unknown/bound values, partial writes, retry, deferred long-input restore (no Windows runtime)\n";
}
