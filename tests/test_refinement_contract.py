"""Contracts for integration paths not executable in portable tests."""
import re,unittest
from pathlib import Path
S=Path(__file__).resolve().parents[1]/'src'
def code(name):return re.sub(r'\s+','',(S/name).read_text())
class Refinement(unittest.TestCase):
    def test_scope_and_native_width_only(self):
        t=code('Target.inc')
        self.assertIn('!editor&&cfg.widthOnly',t)
        self.assertIn('if(ok&&!editor&&!cfg.widthOnly)ok=ApplyDisplay',t)
        self.assertIn('!FindGrid(e)',t)
    def test_environment_not_render_feedback(self):
        t=code('Target.inc')
        self.assertIn('root.Size()',t);self.assertIn('recapturedRevision==environmentRevision',t)
        self.assertEqual(t.count('e.ActualWidth()'),1)
        self.assertIn('if(!native){',t)
    def test_value_ownership(self):
        t=code('Ownership.inc'); saved=t.split('structSaved{',1)[1].split('};',1)[0]
        self.assertNotIn('IInspectableoriginal',saved)
        self.assertIn('PropertyGetterproperty',saved)
        self.assertIn('static_assert(std::is_arithmetic_v<T>',t)
        self.assertNotIn('DropForeignPayload()',code('Runtime.inc'))
    def test_rename_input_and_ime(self):
        r=code('Runtime.inc')
        self.assertIn('TextCompositionStarted',r);self.assertIn('TextCompositionEnded',r)
        self.assertIn('t.ime->signal->composing&&s.cfg.editorShrink',r)
        self.assertIn('if(t.imeUnavailable)cfg.editorShrink=false',r)
        self.assertNotIn('ed.Text(',code('RenameLimit.inc').replace('ed.Text().size()',''))
    def test_readback_revision_and_tooltip(self):
        t=code('Target.inc');self.assertIn('VerifyCurrent(verifyRevision,appliedRevision,MatchText(current))',t)
        self.assertIn('SyncTooltip(label,cfg,trimmed)',t)
        self.assertIn('Ownershipown,tooltipOwn;',t)
        self.assertIn('!own.StillOwns(e)',t)
    def test_long_text_limits(self):
        t=code('Target.inc');self.assertIn('!tv3refine::CanCache(k.textLength)',t)
        self.assertIn('total>tv3refine::cacheUnits',t)
        self.assertIn('elseif(oversized)',t)
if __name__=='__main__':unittest.main()
