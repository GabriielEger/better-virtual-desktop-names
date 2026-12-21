import unittest
from pathlib import Path
import re
S=Path(__file__).resolve().parents[1]/'src'
def source(name):return re.sub(r'\s+','',(S/name).read_text())
class RenameContract(unittest.TestCase):
 def test_scope(self):
  t=source('Target.inc'); u=t.split('voidUpdate(',1)[1]
  self.assertLess(u.index('autogrid=FindGrid(e);if(!grid)return;'),u.index('if(editor)ApplyRenameLimit(ed,cfg);'))
  self.assertLess(u.index('if(editor)ApplyRenameLimit(ed,cfg);'),u.index('if(editor&&!cfg.editorExpand&&!cfg.editorShrink)'))
 def test_ownership(self):
  t=source('RenameLimit.inc')
  self.assertIn('own.Put(ed,&c::TextBox::MaxLengthProperty,requested)',t)
  self.assertIn('if(!own.Restore(e))returnfalse;attempted=false;attempts=0;',t)
  self.assertNotIn('.Text(',t.replace('ed.Text().size()',''))
  self.assertIn('SafeRestoreLimit(original,ed.Text().size()',t)
  self.assertIn('boolrenameOk=renameLimit.Restore(e);pendingLimitRestore=!renameOk;boollayoutOk=RestoreLayout(e);',source('Target.inc'))
 def test_enabled_by_default(self):
  self.assertIn('ExtendLimit: true',(S/'Settings.yaml').read_text())
  self.assertIn('NameLimit: 256',(S/'Settings.yaml').read_text())
if __name__=='__main__':unittest.main()
