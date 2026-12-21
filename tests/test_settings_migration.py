import json, subprocess, sys, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from migrate_settings import convert, GROUPS, unique
class SettingsMigration(unittest.TestCase):
    def test_all_27_defaults_map_one_to_one(self):
        defaults=json.loads((ROOT/'tests/settings_manifest.json').read_text())
        legacy={k:v for k,v in defaults.items() if k!='navigation.ScrollAnywhere'}
        inverse={v:k for k,v in GROUPS.items()}
        old={inverse[k.split('.')[0]]+('.'+k.split('.',1)[1] if '.' in k else ''):v for k,v in legacy.items()}
        self.assertEqual(len(old),27)
        migrated,count=convert(old)
        self.assertEqual((migrated,count),(legacy,27))
        self.assertNotIn('navigation.ScrollAnywhere',migrated)
        # Explicit navigation.ScrollAnywhere survives untouched
        kept,count2=convert({'tv3Profile':'adaptive','navigation.ScrollAnywhere':False})
        self.assertEqual((kept,count2),({'profile':'adaptive','navigation.ScrollAnywhere':False},1))
    def test_nested_and_custom_values(self):
        self.assertEqual(convert({'tv3Profile':'custom','tv3Text':{'NormalFont':'14.5'},'tv3Editor.NameLimit':512,'other':False}),({'profile':'custom','text':{'NormalFont':'14.5'},'editor.NameLimit':512,'other':False},3))
        self.assertEqual(convert({'profile':'width'}),({'profile':'width'},0))
    def test_conflicts(self):
        for d in ({'tv3Profile':'x','profile':'x'},{'tv3Text':{'NormalFont':'11'},'text.NormalFont':'12'},[]):
            with self.assertRaises(ValueError):convert(d)
        with self.assertRaises(ValueError):json.loads('{"a":1,"a":2}',object_pairs_hook=unique)
    def test_cli_no_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            a=Path(tmp)/'backup with spaces.json'; b=Path(tmp)/'new.json';a.write_text('{"tv3Profile":"width"}')
            cmd=[sys.executable,str(ROOT/'tools/migrate_settings.py'),'--input',str(a),'--out',str(b)]
            self.assertEqual(subprocess.run(cmd,capture_output=True).returncode,0)
            self.assertEqual(json.loads(b.read_text()),{'profile':'width'})
            self.assertNotEqual(subprocess.run(cmd,capture_output=True).returncode,0)
            self.assertEqual(a.read_text(),'{"tv3Profile":"width"}')
