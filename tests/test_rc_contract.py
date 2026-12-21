"""Release candidate integration contracts (not real XAML execution)."""
from pathlib import Path
import re,unittest
S=Path(__file__).resolve().parents[1]/'src'
def c(n):return re.sub(r'\s+','',(S/n).read_text())
class ReleaseCandidate(unittest.TestCase):
    def test_weak_release_and_checked_resolution(self):
        t=c('WeakTarget.inc'); r=c('Runtime.inc')
        self.assertIn('try_as<winrt::impl::IWeakReferenceSource>()',t)
        self.assertIn('marshaled=winrt::agile_ref<Ref>{direct};',t)
        self.assertIn('winrt::check_hresult(hr);returnresult;',t)
        self.assertNotIn('item.second.release()',r)
        self.assertIn('if(tv3hardening::ReapableEmptyDeadOwner(**it))',r)
    def test_terminal_readback(self):
        t=c('Target.inc'); self.assertIn('TrimConfirmationtrimConfirmation',t)
        self.assertIn('trimConfirmation.Confirm(appliedRevision,true,true)',t)
        self.assertIn('Resultfallback{tv3fit::Stage::Overflow,key->normal,1,false,true}',t)
        self.assertIn('result=fallback;++appliedRevision;',t)
        self.assertEqual(t.count('e.ActualWidth()'),1)
    def test_settings_cap_isolation(self):
        t=c('Target.inc');r=c('Runtime.inc')
        self.assertIn('returnRestoreLayout(e);',t.split('boolRestoreForSettings',1)[1].split('voidApplyRenameLimit',1)[0])
        self.assertIn('RestoreThread(s,true,resetRename)',r)
        self.assertIn('entry.pendingLimitRestore',r)
        self.assertIn('SafeRestoreLimit(renameLimit.original,ed.Text().size()',t)
    def test_no_generic_hstring_hooks(self):
        r=c('Runtime.inc'); n=c('NativeHooks.inc')
        self.assertNotIn('WindowsGetStringRawBuffer(changedText',r)
        self.assertNotIn('StringPutHook',n)
        self.assertIn('entry.NewTextMismatch(label.Text())',r)
        self.assertIn('entry.NewTextMismatch(editor.Text())',r)
    def test_close_and_budget(self):
        g=c('Geometry.inc');t=c('Target.inc')
        self.assertIn('reserve=std::max(reserve,cellStart+cell-*closeLeft)',g)
        self.assertIn('width==a.width&&height==a.height&&singleHeight==a.singleHeight',t)
    def test_settings_lifetime_and_bootstrap(self):
        h=c('Lifecycle.inc');self.assertIn('Guardguard;if(!guard||stopping.load()||!registry)',h)
        self.assertIn('waitingforin-flightsymbolresolution',h)
        self.assertIn('GetModuleHandleW(L"Windows.UI.Xaml.dll")!=nullptr,GetModuleHandleW(L"twinui.pcshell.dll")!=nullptr',h)
if __name__=='__main__':unittest.main()
