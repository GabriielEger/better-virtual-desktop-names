from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]
def read(n):return (R/'src'/n).read_text()
class SecondReview(unittest.TestCase):
    def test_unsolicited_endpoint_destroy_publishes_result(self):
        e=read('OwnerEndpoint.inc')
        part=e.split('if (message == WM_NCDESTROY)',1)[1].split('static bool RegisterEndpoint',1)[0]
        self.assertLess(part.index('deliveryStopped.store(true)'),part.index('DetachOwner(*state)'))
        self.assertLess(part.index('End::Closing'),part.index('DetachOwner(*state)'))
        self.assertNotIn('cleaned.store(true)',part)
        self.assertIn('endpointEnd.store(detached ? End::Detached : End::Lost)',part)
        self.assertIn('KillTimer(hwnd, kRetry)',part)
    def test_dead_owner_inspection_and_recovery(self):
        e=read('OwnerEndpoint.inc')+read('OwnerCleanup.inc');r=read('Runtime.inc');h=read('Lifecycle.inc')
        self.assertIn('WaitForSingleObject(thread, 0) == WAIT_OBJECT_0',r)
        self.assertIn('dead ? DeadOwnerWitnesses(*s) : 0',e)
        self.assertIn('dead && s->entries.empty() && s->pendingRoots.empty()',e)
        for v in ('events->LiveDelegates()', 'ime->witness.Live()', 'watch->witness.Live()', 'listEvents.LiveDelegates()'):
            self.assertIn(v,r)
        self.assertNotIn('RetainImageForOrphan',e)
        self.assertNotIn('retainedImage',h)
        self.assertIn('GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT',e)
        self.assertLess(h.index('if (state->abandoned)'),h.index('DisposeThread(state);'))
        self.assertIn('abandonedThreadStates=%u',h)
        self.assertIn('RecoverEndpoint(*s)',e)
        self.assertIn('if (witnesses) return CleanupAction::Wait;',read('EventRuntimePolicy.hpp'))
    def test_narrow_list_and_scoped_recovery(self):
        e=read('RecoveryTransport.inc');r=read('Runtime.inc');n=read('NativeHooks.inc')
        self.assertIn('SetWindowsHookExW(WH_CALLWNDPROC, RecoveryHook, nullptr, s.tid)',e)
        self.assertIn('UnhookWindowsHookEx(hook)',e)
        self.assertIn('if (!stopping.load()',e)
        self.assertIn('AllowRootLayout(listActive',r)
        self.assertIn('DesktopsList',n)
        self.assertIn('candidate.listProbePending = true;',n)
        self.assertIn('if (candidate.listProbePending)',n)
        self.assertIn('!onlyRoot && now >= candidate.listProbeAt',n)
        self.assertIn('candidate.listProbeAt = now + 250;',n)
        self.assertIn('ContainerContentChanging', (R/'experimental/NativeListEvents.hpp').read_text())
        self.assertNotIn('RetainImageForOrphan',(R/'task-view-desktop-name-fixes.wh.cpp').read_text())
    def test_delivery_fence_used_by_every_callback(self):
        r=read('Runtime.inc');n=(R/'experimental/NativeElementEvents.hpp').read_text()
        self.assertEqual(r.count('if (deliveryStopped.load() || !owner.Owns(window)'),2)
        self.assertIn('EarlyTarget, id, &s.deliveryStopped',r)
        self.assertIn('if (DeliveryStopped()) return;',n)
        self.assertIn('if (DeliveryStopped()) return false;',n)
        self.assertIn('PASS delivery fence while delegates retained',(R/'experimental/native_event_probe.cpp').read_text())

    def test_list_probe_cooldown_keeps_deferred_work(self):
        n=read('NativeHooks.inc')
        section=n.split('if (candidate.listProbePending)',1)[1].split('if (!candidate.dirty)',1)[0]
        self.assertIn('more = true;',section)
        self.assertIn('candidate.dirty = true; candidate.next = 0;',section)
        plan=n.split('const auto listAction =',1)[1].split('walked = true;',1)[0]
        self.assertIn('PlanListProbe(',plan)
        self.assertIn('if (listAction == ListAction::Wait)',plan)
        self.assertLess(plan.index('candidate.listProbePending = true;'),plan.index('candidate.listProbePending = false;'))
        self.assertIn('more = true;',plan)
        self.assertIn('if (listAction == ListAction::Bind)',plan)
        self.assertNotIn('if (!onlyRoot) candidate.listProbePending = false;',n)
