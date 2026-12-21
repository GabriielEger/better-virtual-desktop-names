"""Event integration source contracts; actual Windows remains a separate gate."""
from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[1]
def read(name): return (ROOT/'src'/name).read_text()
class ReviewRuntime(unittest.TestCase):
    def test_no_global_message_or_loader_hooks(self):
        source=(ROOT/'task-view-desktop-name-fixes.wh.cpp').read_text()
        for name in ('DispatchMessageW','DispatchHook','dispatchOriginal','PeekHook','peekOriginal','LoadLibraryExW','ProbeTracked','ObserveInput'):
            self.assertNotIn(name,source)
        self.assertNotIn('SetWindowsHookEx(',source)
        self.assertIn('PeekMessageW(&msg, window',read('OwnerEndpoint.inc')) # private teardown only
    def test_private_endpoint_and_bounded_retries(self):
        r=read('Runtime.inc'); e=read('OwnerEndpoint.inc')
        self.assertIn('HWND_MESSAGE',r)
        self.assertIn('SetTimer(s.endpoint.load(), kRetry, 16, nullptr)',e)
        self.assertIn('rootsPending || s.work',e)
        self.assertIn('KillTimer',e)
        self.assertIn('state->inEndpoint || inside',e)
        self.assertNotIn('EnumThreadWindows',e)
    def test_bootstrap_independent(self):
        h=read('Lifecycle.inc'); b=h.split('static DWORD WINAPI Bootstrap',1)[1].split('static void ReleaseBootstrap',1)[0]
        self.assertIn('WaitBootstrapRetry(delay)',b)
        self.assertLess(b.index('CanActivate('),b.index('Wh_ApplyHookOperations()'))
        self.assertIn('RegisterEndpoint()',h.split('BOOL Wh_ModInit()',1)[1])
    def test_revoke_before_unload_and_destroy_before_ack(self):
        h=read('Lifecycle.inc'); e=read('OwnerEndpoint.inc'); r=read('Runtime.inc')
        before=h.split('void Wh_ModBeforeUninit()',1)[1].split('void Wh_ModUninit()',1)[0]
        self.assertLess(before.index('stopping.store(true)'),before.index('workGate.Close()'))
        self.assertLess(before.index('while (!workGate.Idle())'),before.index('CleanupOwners()'))
        self.assertLess(before.index('CleanupOwners()'),before.index('UnregisterEndpoint()'))
        detach=e.split('static bool DetachOwner',1)[1].split('static LRESULT CALLBACK EndpointProc',1)[0]
        self.assertLess(detach.index('target.second->Detach()'),detach.index('RestoreThread(s)'))
        self.assertLess(detach.index('if (!detached) return false'),detach.index('s.entries.clear()'))
        clean=e.split('if (message == kCleanup)',1)[1].split('if (message == WM_NCDESTROY)',1)[0]
        self.assertLess(clean.index('DetachOwner'),clean.index('DestroyWindow'))
        self.assertLess(clean.index('DestroyWindow'),clean.index('cleaned.store(true)'))
        self.assertIn('events->CanRelease()',r);self.assertIn('!witness.Live()',r)
        self.assertIn('SendMessageW(owned ? hwnd : backup, kCleanup',read('OwnerCleanup.inc'))
        self.assertNotIn('SendMessageTimeoutW(',e)
    def test_generic_hooks_and_calibration_absent(self):
        native=read('NativeHooks.inc')
        for old in ('Calibrate(', 'CaptureDirect(', 'NameGetHook', 'StringPutHook', 'FrameworkElementGenerated::get_Name','FrameworkElementGenerated::put_Name','TextBlockGenerated::','TextBoxGenerated::'):
            self.assertNotIn(old,native)
        self.assertEqual(native.count('&candidates['),5)
    def test_early_and_proved_discovery(self):
        n=read('NativeHooks.inc'); r=read('Runtime.inc'); e=read('OwnerEndpoint.inc'); t=read('Target.inc')
        capture=n.split('static void InspectRoot(',1)[1].split('static void TryCurrentWindow',1)[0]
        self.assertIn('QueueRoot(',capture); self.assertNotIn('Walk(',capture); self.assertNotIn('Tick(',capture)
        self.assertIn('VirtualDesktopBar',n); self.assertIn('budget.maxNodes = tv3eventpolicy::CrossThreadNodes(candidate.attempts);',n)
        scan=n.split('static bool ScanRoots(',1)[1]
        self.assertLess(scan.index('anchor = FindAnchor(root, budget)'),scan.index('std::make_unique<RootWatch>'))
        self.assertIn('!FindGrid(e) || !EnsureThread()',r)
        self.assertIn('TryEarlyOwnerPass(window, rootId)',r); self.assertIn('AfterShow();',read('Lifecycle.inc'))
        self.assertIn('RunOwnerWork(*local)',e); self.assertIn('FirstGeometryReady',t)
        self.assertNotIn('now - sampleAt < 40',t)
        self.assertIn('item.entry.ApplyRenameLimit',r)
        self.assertIn('t.events->Drain',r)

    def test_early_fit_scope_and_fallback(self):
        r=read('Runtime.inc'); n=read('NativeHooks.inc'); ep=read('OwnerEndpoint.inc'); h=read('Lifecycle.inc')
        early=r.split('static void EarlyTarget(HWND hwnd, Event event, void* id) noexcept {',1)[1].split('static void Tick()',1)[0]
        self.assertIn('s.entries.find(id)',early)
        self.assertIn('Guard guard',early)
        self.assertIn('EarlyTargetAllowed',early)
        self.assertIn('t.ime->signal->composing',early)
        self.assertNotIn('Detach(',early); self.assertNotIn('ScanRoots(',early)
        self.assertIn('t.retire = true',early)
        adapter=(ROOT/'experimental'/'NativeElementEvents.hpp').read_text()
        self.assertLess(adapter.index('queue.Invalidate(Bit(event)'),adapter.index('early(endpoint, event, cookie)'))
        self.assertIn('ledger.Dispatch(owner.Id()',adapter)
        self.assertIn('event != Event::Unloaded',adapter)
        self.assertIn('ScanRoots(true, rootId)',ep)
        self.assertIn('budget.earlyWalk = onlyRoot != nullptr',n)
        self.assertIn('FitDiscovered(item, e, s)',r)
        self.assertIn('if (!e.IsLoaded() && !Session()) return',r)
        self.assertIn('if (!anchor.IsLoaded() && !Session())',n)
        self.assertEqual(h.count('BeforeShow();'),3)
        self.assertIn('RunOwnerWork(*local, true)',ep)
        before=ep.split('static void BeforeShow() noexcept {',1)[1].split('static void AfterShow()',1)[0]
        self.assertLess(before.index('WakeOwners(true);'),before.index('if (!local'))
        self.assertNotIn('SendMessageW(',before)
        self.assertIn('if (DesktopBar(anchor)) Walk(anchor',n)
        self.assertIn('GEOMETRY_WAIT',read('Target.inc'))

    def test_hover_independent_owner_wake_and_weak_root(self):
        r=read('Runtime.inc'); n=read('NativeHooks.inc'); ep=read('OwnerEndpoint.inc')
        watch=r.split('struct RootWatch {',1)[1].split('struct EditorSignal',1)[0]
        self.assertIn('WeakTarget source;',watch)
        self.assertNotIn('x::FrameworkElement source{',watch)
        self.assertIn('if (witness.Live()) return false;',watch)
        hidden=n.split('if (candidate.watch && candidate.watch->signal->unloaded',1)[1].split('if (anchor &&',1)[0]
        self.assertNotIn('candidate.Detach()',hidden)
        self.assertIn('VirtualDesktopBarElement',n)
        self.assertIn('RetryMaterialization(budget.targets',n)
        self.assertIn('state->showPending = true;',ep)
        self.assertIn('std::exchange(s.showPending, false)',ep)
        self.assertIn('show ? kShow : kUpdate',ep)
        self.assertIn('!item.second.anchor && !item.second.watch',n)
        self.assertIn('(!Session() && !proved && !nativeAssignment)',n)
