#include "../src/HardeningPolicy.hpp"
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cwchar>
#include <initializer_list>
#include <iostream>
#include <mutex>
#include <vector>
#define WINAPI
#define CALLBACK
#define ARRAYSIZE(x) (sizeof(x)/sizeof((x)[0]))
using DWORD=unsigned long;using ULONGLONG=unsigned long long;using HRESULT=long;using BOOL=int;
using UINT=unsigned;using LPCWSTR=const wchar_t*;using PCWSTR=LPCWSTR;
using HANDLE=void*;using HMODULE=void*;using HWND=void*;using LPARAM=std::intptr_t;using LRESULT=std::intptr_t;
struct MSG{unsigned message=0;};using LPMSG=MSG*;
constexpr BOOL TRUE=1,FALSE=0;constexpr DWORD WAIT_OBJECT_0=0,WAIT_TIMEOUT=258,INFINITE=0xffffffff;
static DWORD shellPid=1;static bool loadedXaml=true,loadedHost=true,applyOk=true,resolveOk=true;
static unsigned xamlCount=1,hostMatches=3,hookCount=0,applyCount=0,resolveCalls=0,signals=0,closed=0,freed=0;
static bool duplicateHost=false, endpointAvailable=true;
static ULONGLONG clockMs=1000;static unsigned waitCursor=0;
static bool lateArrival=false, failWait=false;
static unsigned transientHostFailures=0, emptyWaits=0;
static int xamlTag,hostTag,stopTag,workerTag,shellTag;
static HWND GetShellWindow(){return shellPid?&shellTag:nullptr;}
static DWORD GetWindowThreadProcessId(HWND,DWORD* pid){*pid=shellPid;return 1;}
static DWORD GetCurrentProcessId(){return 1;}
static HMODULE GetModuleHandleW(PCWSTR name){
    if(!std::wcscmp(name,L"Windows.UI.Xaml.dll"))return loadedXaml?&xamlTag:nullptr;
    if(!std::wcscmp(name,L"twinui.pcshell.dll"))return loadedHost?&hostTag:nullptr;
    return nullptr;
}
static BOOL GetModuleHandleExW(DWORD,PCWSTR name,HMODULE* out){
    if(!std::wcscmp(name,L"twinui.pcshell.dll") && transientHostFailures){
        --transientHostFailures; *out=nullptr; return FALSE;
    }
    *out=GetModuleHandleW(name);return *out!=nullptr;
}
static BOOL FreeLibrary(HMODULE){++freed;return TRUE;}
static ULONGLONG GetTickCount64(){return clockMs++;}
static BOOL SetEvent(HANDLE){++signals;return TRUE;}
static HANDLE CreateEventW(void*,BOOL manual,BOOL,PCWSTR){assert(manual);return &stopTag;}
static HANDLE CreateThread(void*,std::size_t,DWORD(*)(void*),void*,DWORD,DWORD*){return &workerTag;}
static std::vector<DWORD> delays;
static DWORD WaitForSingleObject(HANDLE handle,DWORD timeout){
    if(handle!=&stopTag)return WAIT_OBJECT_0;
    delays.push_back(timeout);
    if(failWait)return 0xffffffff;
    if(emptyWaits){--emptyWaits;return WAIT_TIMEOUT;}
    if(lateArrival){
        ++waitCursor;
        if(waitCursor==1){shellPid=1;}
        else if(waitCursor==2){loadedXaml=true;}
        else if(waitCursor==3){loadedHost=true;}
        else return WAIT_OBJECT_0;
        return WAIT_TIMEOUT;
    }
    return WAIT_OBJECT_0;
}
static BOOL CloseHandle(HANDLE){++closed;return TRUE;}
static void Sleep(DWORD ms){clockMs+=ms;}
template<class... T> static void Wh_Log(T...){}
static BOOL Wh_SetFunctionHook(void* address,void*,void** original){
    ++hookCount;if(original)*original=address;return TRUE;
}
static BOOL Wh_ApplyHookOperations(){++applyCount;return applyOk;}
namespace WindhawkUtils {
template<class T> static BOOL SetFunctionHook(T a,T h,T* o){return Wh_SetFunctionHook(reinterpret_cast<void*>(a),reinterpret_cast<void*>(h),reinterpret_cast<void**>(o));}
struct SYMBOL_HOOK {std::initializer_list<PCWSTR> names;void** originalFunction;void* hookFunction;bool optional;};
static bool HookSymbols(HMODULE, SYMBOL_HOOK* hooks,std::size_t count){
    ++resolveCalls;
    for(std::size_t i=0;i<count&&i<hostMatches;++i)*hooks[i].originalFunction=reinterpret_cast<void*>(static_cast<std::uintptr_t>(duplicateHost?10:10+i));
    return resolveOk;
}
}
namespace tv3 {
struct Config{int value=0;bool scrollAnywhere=false;};
struct ThreadState{DWORD tid=1;std::atomic<bool> cleaned{false};bool restored=true, abandoned=false;};
struct Registry{std::mutex mutex;std::vector<ThreadState*> threads;Config config;};
static Registry* registry=nullptr;

static std::atomic<bool> stopping{false},nativeReady{false},scrollEnabled{false};
static std::atomic<unsigned> generation{1},discovered{0},appliedErrors{0};
static void MarkShowThread(){}
static unsigned beforeShows=0,shows=0,wakes=0,cleanups=0,unregisters=0;
static std::vector<int> showOrder;
struct MockGate{bool closed=false;void Close(){closed=true;} bool Idle(){return true;}};static MockGate workGate;
struct Guard { explicit operator bool() const { return true; } };
static Config ReadConfig(){return {7,false};}
static unsigned disposedStates=0;
static void DisposeThread(ThreadState* s){++disposedStates;delete s;}
static void BeginSession(){}
static void Arm(){}
static void BeforeShow(){++beforeShows;showOrder.push_back(1);}
static void AfterShow(){++shows;showOrder.push_back(3);}
static HRESULT MockShowTask(void*,void*,void*,int){showOrder.push_back(2);return 0;}
static HRESULT MockShowSwitcher(void*,void*,int){showOrder.push_back(2);return 0;}
static void WakeOwners(){++wakes;}
static bool RegisterEndpoint(){return endpointAvailable;}
static void UnregisterEndpoint(){++unregisters;}
static void CleanupOwners(){assert(stopping && !nativeReady && workGate.closed);++cleanups;for(auto* s:registry->threads)s->cleaned=true;}
static bool ExecutableInModule(HMODULE,void* p){return p!=nullptr;}
static unsigned InstallXaml(HMODULE){return xamlCount;}
#include "../src/Lifecycle.inc"
static void reset(){
    using namespace tv3;
    stopping=false;nativeReady=false;scrollEnabled=false;bootstrapDone=false;workGate.closed=false;disposedStates=0;
    shellPid=1;loadedXaml=loadedHost=applyOk=resolveOk=true;duplicateHost=false;endpointAvailable=true;
    xamlCount=1;hostMatches=3;hookCount=applyCount=resolveCalls=signals=closed=freed=0;beforeShows=shows=wakes=cleanups=unregisters=0;showOrder.clear();waitCursor=0;lateArrival=false;failWait=false;transientHostFailures=emptyWaits=0;delays.clear();
}
static void run(){using namespace tv3;assert(Wh_ModInit());assert(hookCount==0);Wh_ModAfterInit();Bootstrap(nullptr);}
static void stop(){Wh_ModBeforeUninit();Wh_ModUninit();}
int main(){
    using namespace tv3;
    reset();run();assert(nativeReady&&bootstrapDone&&applyCount==1&&resolveCalls==1&&hookCount==3);Wh_ModSettingsChanged();assert(registry->config.value==7&&generation>1&&wakes==1);stop();assert(!registry&&freed==2&&closed==2);
    reset();endpointAvailable=false;assert(!Wh_ModInit());assert(!registry&&applyCount==0&&hookCount==0);
    reset();shellPid=2;assert(!Wh_ModInit());assert(hookCount==0);
    reset();shellPid=0;run();assert(!nativeReady&&applyCount==0&&hookCount==0);stop();
    reset();loadedXaml=false;run();assert(!nativeReady&&resolveCalls==0&&hookCount==0);stop();
    reset();hostMatches=0;run();assert(!nativeReady&&applyCount==0);stop();
    reset();xamlCount=0;run();assert(!nativeReady&&applyCount==0);stop();
    reset();duplicateHost=true;run();assert(!nativeReady&&hookCount==0);stop();
    reset();applyOk=false;run();assert(!nativeReady&&applyCount==1);stop();
    reset();resolveOk=false;run();assert(!nativeReady&&applyCount==0);stop();
    reset();assert(Wh_ModInit());Wh_ModAfterInit();stopping=true;Bootstrap(nullptr);assert(!nativeReady&&applyCount==0);stop();
    reset();shellPid=0;loadedXaml=loadedHost=false;lateArrival=true;run();assert(nativeReady&&waitCursor==3&&resolveCalls==1&&applyCount==1);assert((delays==std::vector<DWORD>{125,250,500}));stop();
    reset();loadedHost=false;emptyWaits=5;run();
    assert(!nativeReady&&hookCount==0&&resolveCalls==0);
    assert((delays==std::vector<DWORD>{125,250,500,1000,1000,1000}));stop();
    reset();loadedHost=false;failWait=true;run();
    assert(!nativeReady&&resolveCalls==0&&hookCount==0&&delays.size()==1);stop();
    reset();transientHostFailures=1;emptyWaits=1;run();
    assert(nativeReady&&freed==1&&applyCount==1&&resolveCalls==1&&delays.size()==1);
    stop();assert(freed==3);
    reset();run();registry->threads.push_back(new ThreadState);stop();
    assert(cleanups==1&&unregisters==1&&!registry);
    reset();run();showTask=showGaming=MockShowTask;showSwitcher=MockShowSwitcher;
    assert(ShowTaskHook(nullptr,nullptr,nullptr,0)==0);
    assert(ShowGamingHook(nullptr,nullptr,nullptr,0)==0);
    assert(ShowSwitcherHook(nullptr,nullptr,0)==0);
    assert(beforeShows==3&&shows==3&&(showOrder==std::vector<int>{1,2,3,1,2,3,1,2,3}));
    stopping=true;showOrder.clear();assert(ShowTaskHook(nullptr,nullptr,nullptr,0)==0);
    assert((showOrder==std::vector<int>{2}));stop();
    // Exercise the actual Wh_ModUninit branch; abandoned owner records must
    // not run a destructor on this engine thread. Release the fake record
    // only in the mock, after testing the production branch.
    reset();run();auto* orphan = new ThreadState;orphan->abandoned=true;
    registry->threads.push_back(orphan);registry->threads.push_back(new ThreadState);
    stop();assert(!registry && disposedStates==1);
    assert(orphan->abandoned);assert(Wh_ModInit() && registry);stop();delete orphan;
    std::cout<<"PASS lifecycle adapter mock: 20 scenarios (no Win32/XAML execution)\n";
}
