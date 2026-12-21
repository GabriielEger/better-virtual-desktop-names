"""Static integration contracts; not a Windows runtime test."""
import unittest
from pathlib import Path
import re
S=Path(__file__).resolve().parents[1]/'src'
def source(name):
    return re.sub(r'\s+', '', (S/name).read_text())
class Contract(unittest.TestCase):
    def test_idle_gate(self):
        text=source('Runtime.inc')
        self.assertIn('if(t.retire||t.suspend||!t.attached||!entry.request.Active(now))continue;',text)
        self.assertNotIn('lastTick<100',text)
    def test_geometry_frozen(self):
        text=source('Target.inc')
        self.assertEqual(text.count('GetGeometry('),1)
        self.assertIn('if(!native){',text)
        before, rest = text.split('if(verifyAt){',1)
        _, after = rest.split('if(failed',1)
        self.assertNotIn('e.ActualWidth()',before+after)
        self.assertIn('if(key&&key->Same(next)){',text)
        self.assertIn('envChange.Confirm(*environment,current,now)',text)
        self.assertIn('recapturedRevision=environmentRevision',text)
    def test_discovery_not_rearmed_by_text(self):
        text=source('NativeHooks.inc')
        self.assertNotIn('Arm();',text)
        self.assertIn('if((!Session()&&!proved&&!nativeAssignment)||!EnsureThread())return;',text)
    def test_no_parent_writes(self):
        text=source('Target.inc')
        self.assertNotIn('own.Put(grid',text)
        self.assertNotIn('::HeightProperty()',text)
        self.assertNotIn('::VerticalAlignmentProperty()',text)
    def test_fit_metrics_and_readback(self):
        measure=source('NativeMeasure.inc')
        self.assertIn('wrap?lh:nativeLine',measure)
        self.assertIn('tv3fit::MeasuredFits(d.Width,d.Height,width,height,lineLimit,wrap)',measure)
        target=source('Target.inc')
        self.assertIn('own.RestoreOne(tb,&x::FrameworkElement::MaxHeightProperty)',target)
        self.assertIn('probe.nativeLine=originalLine',target)
        verification=target.split('if(verifyAt){',1)[1].split('if(failed',1)[0]
        self.assertNotIn('own.Put',verification)
        self.assertIn('SyncTooltip(label,cfg,trimmed)',verification)
        self.assertIn('VerifyCurrent(verifyRevision,appliedRevision,MatchText(current))',verification)
        self.assertIn('VERIFY',verification)
        self.assertIn('try{if(key&&result&&native',verification)
    def test_version(self):
        self.assertIn('3.0.11',(S/'Header.inc').read_text())
        self.assertIn('3.0.11',(S/'Lifecycle.inc').read_text())
if __name__=='__main__': unittest.main()
