#include "../src/EventRuntimePolicy.hpp"
#include <atomic>
#include <cassert>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
using ULONGLONG=unsigned long long;
using HWND=void*; using DWORD=unsigned long; using WPARAM=unsigned long long; using LPARAM=long long; using LRESULT=long long;
using namespace tv3eventpolicy;
constexpr unsigned kCleanup=123;
struct MockRecords {bool has=false; bool empty() const noexcept{return !has;}};
struct ThreadState;
struct Window {ThreadState* owner; bool valid=true;};
struct ThreadState {
 DWORD tid=1; Window primary{this},secondary{this};
 std::atomic<HWND> endpoint{&primary},recovery{&secondary}; void* thread=this;
 bool dead=false,alive=true,restored=true,abandoned=false; unsigned witnesses=0;
 std::atomic<bool> cleaned{false},deliveryStopped{false},cleanupJoined{false};
 std::atomic<EndpointEnd> endpointEnd{EndpointEnd::Active}; MockRecords entries,pendingRoots;
 bool Dead() const noexcept{return dead;} bool Alive() const noexcept{return alive;}
};
struct Registry {std::vector<ThreadState*> threads;}; static Registry* registry=nullptr;
static unsigned sends=0,sleeps=0,recoveries=0,inspections=0,recoveryFailures=0,sendFailures=0,closed=0;
static ThreadState* transition=nullptr; static unsigned mode=0, transitionAt=1;
static ULONGLONG clockMs=0;
static unsigned timeoutLogs=0, timeoutWitnesses=0;
static ULONGLONG GetTickCount64(){return clockMs;}
static bool OwnsEndpoint(ThreadState const& s,HWND h) noexcept{return h && (h==&s.primary||h==&s.secondary)&&static_cast<Window*>(h)->valid;}
static unsigned DeadOwnerWitnesses(ThreadState const& s) noexcept{assert(s.Dead());++inspections;return s.witnesses;}
static void CloseHandle(void*){++closed;}
static bool RecoverEndpoint(ThreadState& s){++recoveries;if(recoveryFailures){--recoveryFailures;return false;}s.secondary.valid=true;s.recovery=&s.secondary;return true;}
static LRESULT SendMessageW(HWND h,unsigned m,WPARAM,LPARAM){++sends;assert(h&&m==kCleanup);auto* s=static_cast<Window*>(h)->owner;assert(s->Alive()&&OwnsEndpoint(*s,h));if(sendFailures){--sendFailures;return 0;}s->entries.has=s->pendingRoots.has=false;s->deliveryStopped=true;s->endpoint=nullptr;s->recovery=nullptr;s->cleaned=true;return 1;}
static void Sleep(unsigned ms){assert(ms==50&&++sleeps<=50);clockMs+=ms;if(transition&&sleeps>=transitionAt){if(mode==1){transition->dead=true;transition->alive=false;}else if(mode==2){transition->witnesses=0;}else if(mode==3){transition->alive=true;}else{transition->endpointEnd=EndpointEnd::Detached;}transition=nullptr;}}
template<class...T> static void Wh_Log(T...){}
static void Wh_Log(const wchar_t* fmt, DWORD, unsigned w, bool){
 if(std::wstring(fmt).find(L"CLEANUP DEAD_TIMEOUT")==0){++timeoutLogs;timeoutWitnesses=w;}
}
#include "../src/OwnerCleanup.inc"
static void reset(){sends=sleeps=recoveries=inspections=recoveryFailures=sendFailures=closed=0;transition=nullptr;mode=0;transitionAt=1;clockMs=0;timeoutLogs=timeoutWitnesses=0;}
static void run(ThreadState& s){Registry r{{&s}};registry=&r;CleanupOwners();registry=nullptr;}
static void dead(ThreadState& s){s.dead=true;s.alive=false;s.endpoint=nullptr;s.recovery=nullptr;}
int main(){
 {reset();ThreadState s;s.entries.has=true;run(s);assert(s.cleanupJoined&&s.cleaned&&sends==1&&!recoveries);}
 {reset();ThreadState s;dead(s);run(s);assert(s.cleaned&&s.restored&&!s.abandoned&&!sends);}
 {reset();ThreadState s;dead(s);s.restored=false;run(s);assert(s.cleaned&&!s.restored&&!s.abandoned&&!sends);}
 {reset();ThreadState s;dead(s);s.witnesses=1;transition=&s;mode=2;run(s);assert(s.cleaned&&s.restored&&!s.abandoned&&sleeps==1);}
 {reset();ThreadState s;dead(s);s.entries.has=true;run(s);assert(s.abandoned&&!s.restored&&closed==1&&inspections==1);}
 {reset();ThreadState s;dead(s);s.pendingRoots.has=true;s.witnesses=3;transition=&s;mode=2;run(s);assert(s.abandoned&&sleeps==1&&inspections==2);}
 {reset();ThreadState s;s.endpoint=nullptr;s.endpointEnd=EndpointEnd::Detached;run(s);assert(s.cleanupJoined&&sends==1&&!recoveries);}
 {reset();ThreadState s;s.endpoint=nullptr;s.endpointEnd=EndpointEnd::Lost;run(s);assert(s.cleanupJoined&&sends==1&&!recoveries);}
 {reset();ThreadState s;s.endpoint=nullptr;s.recovery=nullptr;run(s);assert(s.cleanupJoined&&recoveries==1&&sends==1);}
 {reset();ThreadState s;s.endpoint=nullptr;s.recovery=nullptr;recoveryFailures=1;run(s);assert(s.cleanupJoined&&recoveries==2&&sleeps==1);}
 {reset();ThreadState s;s.endpointEnd=EndpointEnd::Closing;transition=&s;run(s);assert(s.cleanupJoined&&sleeps==1);}
 {reset();ThreadState s;s.endpointEnd=EndpointEnd::Closing;transition=&s;mode=1;run(s);assert(s.cleaned&&s.restored&&sleeps==1);}
 {reset();ThreadState s;s.primary.valid=false;run(s);assert(s.cleanupJoined&&sends==1&&!recoveries);}
 {reset();ThreadState s;s.primary.valid=s.secondary.valid=false;run(s);assert(s.cleanupJoined&&recoveries==1);}
 {reset();ThreadState s;s.alive=false;transition=&s;mode=3;run(s);assert(s.cleanupJoined&&sleeps==1);}
 {reset();ThreadState s;sendFailures=1;run(s);assert(s.cleanupJoined&&sends==2&&sleeps==1);}
 {reset();ThreadState s;s.cleaned=true;s.cleanupJoined=true;s.endpoint=nullptr;s.recovery=nullptr;run(s);assert(!sends&&!recoveries);}
 {reset();ThreadState s;dead(s);s.cleaned=true;run(s);assert(s.restored&&!s.abandoned);}
 {reset();ThreadState s;dead(s);s.entries.has=true;s.witnesses=3;run(s);
  assert(s.abandoned&&s.cleaned&&!s.restored&&s.deliveryStopped&&closed==1&&sends==0&&recoveries==0&&clockMs==1000&&sleeps==20&&inspections==21&&timeoutLogs==1&&timeoutWitnesses==3);}
 {reset();ThreadState s;dead(s);s.entries.has=true;s.witnesses=2;transition=&s;mode=2;transitionAt=20;run(s);
  assert(s.abandoned&&s.cleaned&&clockMs==1000&&timeoutLogs==0&&s.witnesses==0);}
 {reset();ThreadState s;s.entries.has=true;s.witnesses=1;s.endpointEnd=EndpointEnd::Closing;transition=&s;mode=1;transitionAt=7;run(s);
  assert(s.abandoned&&s.cleaned&&clockMs==1350&&sleeps==27&&timeoutLogs==1&&timeoutWitnesses==1);}
 {reset();ThreadState s;s.alive=false;transition=&s;mode=3;transitionAt=25;run(s);
  assert(s.cleanupJoined&&!s.abandoned&&clockMs==1250&&sends==1&&timeoutLogs==0);}
 {reset();ThreadState s;dead(s);s.witnesses=1;run(s);
  assert(s.abandoned&&s.cleaned&&closed==1&&timeoutLogs==1&&timeoutWitnesses==1);}
 std::cout<<"PASS production CleanupOwners: 23 simulated owner outcomes (no Win32/XAML execution)\n";
}
