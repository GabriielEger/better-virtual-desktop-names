from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[1]/'src'
def read(n): return (S/n).read_text()
class FirstFrameDiagnosis(unittest.TestCase):
    def test_proved_root_observer_is_primed_without_waiting_for_endpoint(self):
        n=read('NativeHooks.inc')
        prime=n.split('static void PrimeProvedWatch',1)[1].split('static void QueueRoot',1)[0]
        self.assertIn('TaskViewAnchor(root)',prime)
        self.assertIn('candidate.watch->Attach()',prime)
        self.assertNotIn('Walk(',prime); self.assertNotIn('Update(',prime)
        q=n.split('static void QueueRoot',1)[1].split('static void InspectRoot',1)[0]
        self.assertLess(q.index('PrimeProvedWatch(candidate'),q.index('RequestWork(*local)'))
        self.assertIn('ROOT_WATCH_PRIMED',n)
    def test_untested_optional_hooks_removed(self):
        n=read('NativeHooks.inc')
        for name in ('NativeLoadedAddHook','ReadPointerSlot','NativeLoadedInterface','nativeLoadedAddress','FrameworkElementGenerated>::add_Loaded','DesktopWindowXamlSourceGenerated::put_Content'):
            self.assertNotIn(name,n)
        self.assertIn('TimelineBar(anchor)',n)
        self.assertIn('IDesktopWindowXamlSource,class ',n)
        self.assertIn('DesktopWindowXamlSourceGenerated>::put_Content',n)
    def test_lost_wake_and_failed_post(self):
        ep=read('OwnerEndpoint.inc');r=read('Runtime.inc')
        self.assertIn('ConsumeWake(message == kUpdate, blocked, state->posted, state->rerun)',ep)
        self.assertIn('RetryBlockedWake(*state)',ep)
        self.assertIn('SetTimer(state.endpoint.load(), kRetry, 32, nullptr)',ep)
        self.assertIn('if (lifecycle > 0) urgent = true;',r)
        self.assertNotIn('pending = true; urgent = true;',r)
