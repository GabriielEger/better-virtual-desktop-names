// Exercise real Config.inc against deterministic setting getters.
#include "../src/FitEngine.hpp"
#include "../src/Profiles.hpp"
#include "../src/RefinementPolicy.hpp"
#include <cassert>
#include <cwchar>
#include <iostream>
#include <map>
#include <string>
using PCWSTR=const wchar_t*;
static std::map<std::wstring,int> ints{
    {L"customLimits",0},{L"general.ExpandWidth",1},{L"general.WidthPercent",100},{L"general.PreserveNativeLeft",1},{L"general.LeftMargin",4},{L"general.RightGap",2},{L"general.CloseReserve",32},{L"general.AutoReserve",1},{L"general.ExplicitWidth",0},
    {L"text.SingleShrink",1},{L"text.Wrap",1},{L"text.WrapShrink",1},{L"text.MaxLines",2},{L"text.LineHeightPercent",115},{L"text.HeightCap",28},{L"text.Tooltip",1},
    {L"editor.ExtendLimit",1},{L"editor.NameLimit",256},{L"editor.Expand",1},{L"editor.Shrink",0},
    {L"navigation.ScrollAnywhere",1}};
static std::map<std::wstring,std::wstring> strings{{L"profile",L"adaptive"},{L"text.NormalFont",L"0"},{L"text.SingleReduction",L"10"},{L"text.WrapReduction",L"15"},{L"text.MinFont",L"11"},{L"text.Step",L"0.25"},{L"editor.Reduction",L"12.5"}};
static int Wh_GetIntSetting(PCWSTR key){return ints.at(key);}
static PCWSTR Wh_GetStringSetting(PCWSTR key){return strings.at(key).c_str();}
static void Wh_FreeStringSetting(PCWSTR){}
namespace WindhawkUtils { struct StringSetting { PCWSTR value; static StringSetting make(PCWSTR k){return {Wh_GetStringSetting(k)};} PCWSTR get() const{return value;} ~StringSetting(){Wh_FreeStringSetting(value);} }; }
using tv3fit::Policy;
#include "../src/Config.inc"
int main(){
    auto c=ReadConfig();assert(c.expand&&c.autoReserve&&!c.explicitWidth&&c.editorExpand&&!c.editorShrink&&c.tooltip&&c.nativeLeft&&!c.widthOnly&&c.extendRenameLimit&&c.scrollAnywhere);
    assert(c.renameLimit==256&&c.percent==1&&c.left==4&&c.gap==2&&c.reserve==32&&c.normal==0&&c.lineFactor==1.15&&c.heightCap==28&&c.editorPercent==12.5);
    assert(c.policy.singleShrink&&c.policy.wrap&&c.policy.wrapShrink&&c.policy.maxLines==2&&c.policy.singlePercent==10&&c.policy.wrapPercent==15&&c.policy.minimum==11&&c.policy.step==.25);
    ints[L"editor.ExtendLimit"]=0; c=ReadConfig(); assert(!c.extendRenameLimit&&c.renameLimit==256);
    strings[L"profile"]=L"custom";ints[L"general.ExpandWidth"]=0;ints[L"general.WidthPercent"]=50;ints[L"general.PreserveNativeLeft"]=0;ints[L"general.LeftMargin"]=13;ints[L"general.RightGap"]=9;ints[L"general.CloseReserve"]=64;ints[L"general.AutoReserve"]=0;ints[L"general.ExplicitWidth"]=1;
    ints[L"text.SingleShrink"]=0;ints[L"text.Wrap"]=0;ints[L"text.WrapShrink"]=0;ints[L"text.MaxLines"]=3;ints[L"text.LineHeightPercent"]=140;ints[L"text.HeightCap"]=40;ints[L"text.Tooltip"]=0;
    ints[L"editor.ExtendLimit"]=1;ints[L"editor.NameLimit"]=512;ints[L"editor.Expand"]=0;ints[L"editor.Shrink"]=1;
    strings[L"text.NormalFont"]=L"14";strings[L"text.SingleReduction"]=L"13,5";strings[L"text.WrapReduction"]=L"21";strings[L"text.MinFont"]=L"10";strings[L"text.Step"]=L"0.5";strings[L"editor.Reduction"]=L"18";
    c=ReadConfig();assert(!c.expand&&!c.autoReserve&&c.explicitWidth&&!c.editorExpand&&c.editorShrink&&!c.tooltip&&!c.nativeLeft&&!c.widthOnly&&c.extendRenameLimit);
    assert(c.renameLimit==512&&c.percent==.5&&c.left==13&&c.gap==9&&c.reserve==64&&c.normal==14&&c.lineFactor==1.4&&c.heightCap==40&&c.editorPercent==18);
    assert(!c.policy.singleShrink&&!c.policy.wrap&&!c.policy.wrapShrink&&c.policy.maxLines==3&&c.policy.singlePercent==13.5&&c.policy.wrapPercent==21&&c.policy.minimum==10&&c.policy.step==.5);
    strings[L"profile"]=L"width";c=ReadConfig();assert(c.widthOnly&&c.expand&&c.percent==1&&c.normal==0&&!c.policy.singleShrink&&!c.policy.wrap&&!c.policy.wrapShrink);
    strings[L"profile"]=L"readability";c=ReadConfig();assert(!c.widthOnly&&!c.policy.singleShrink&&c.policy.wrap&&c.policy.wrapShrink&&c.policy.wrapPercent==10);
    ints[L"customLimits"]=1;c=ReadConfig();assert(c.policy.wrapPercent==21&&c.policy.minimum==10);
    strings[L"profile"]=L"invalid";c=ReadConfig();assert(c.policy.singleShrink&&c.policy.wrap&&c.policy.wrapShrink);
    strings[L"text.NormalFont"]=L"99";strings[L"text.Step"]=L"n/a";ints[L"editor.NameLimit"]=9000;ints[L"general.LeftMargin"]=-100;
    c=ReadConfig();assert(c.normal==32&&c.policy.step==.25&&c.renameLimit==4096&&c.left==0&&c.scrollAnywhere);
    // Verify navigation.ScrollAnywhere independence across all six profiles
    ints[L"navigation.ScrollAnywhere"]=0;
    for(const wchar_t* prof : {L"adaptive",L"readability",L"single",L"wrap",L"width",L"custom"}){
        strings[L"profile"]=prof;
        c=ReadConfig();assert(!c.scrollAnywhere);
    }
    ints[L"navigation.ScrollAnywhere"]=1;
    for(const wchar_t* prof : {L"adaptive",L"readability",L"single",L"wrap",L"width",L"custom"}){
        strings[L"profile"]=prof;
        c=ReadConfig();assert(c.scrollAnywhere);
    }
    assert(ints.size()+strings.size()==28);
    std::cout<<"PASS actual configuration adapter mock: all 27 legacy defaults + navigation.ScrollAnywhere (default ON), profile independence, clamp, invalid decimal\n";
}
