import hashlib,json,re,unittest
from pathlib import Path
HERE=Path(__file__).resolve().parent
S=HERE.parent/'src'
TOKEN=re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|(?:L|u8|u|U)?"(?:\\.|[^"\\])*"|(?:L|u|U)?\'(?:\\.|[^\'\\])*\'|\w+|[^\s]')
def fingerprint(text):
    tokens=[m.group() for m in TOKEN.finditer(text) if not m.group().startswith(('//','/*'))]
    merged=[]
    for token in tokens:
        m=re.fullmatch(r'(L|u8|u|U)?"(.*)"',token)
        prev=re.fullmatch(r'(L|u8|u|U)?"(.*)"',merged[-1]) if merged else None
        if m and prev and m[1]==prev[1]:
            merged[-1]=(m[1] or '')+'"'+prev[2]+m[2]+'"'
        else:merged.append(token)
    return hashlib.sha256('\0'.join(merged).encode()).hexdigest()
def settings(text):
    group=None;result={}
    for line in text.splitlines():
        m=re.fullmatch(r'(\s*)- (\w+):\s*(.*)',line)
        if not m:continue
        ws,key,value=m.groups()
        if not ws:
            group=key if not value else None
            if value:result[key]=value
        elif len(ws)==2 and group:result[group+'.'+key]=value
    return result
class Preservation(unittest.TestCase):
    def test_native_behavior_modules_token_equal(self):
        expected=json.loads((HERE/'preserved_modules.json').read_text())
        for name,sha in expected.items():
            with self.subTest(module=name):self.assertEqual(fingerprint((S/name).read_text()),sha)
    def test_all_27_settings_defaults_and_reads(self):
        expected=json.loads((HERE/'settings_manifest.json').read_text())
        self.assertEqual(settings((S/'Settings.yaml').read_text()),expected)
        self.assertEqual(len(expected),28)
        self.assertEqual(expected['navigation.ScrollAnywhere'],'true')
        legacy={k:v for k,v in expected.items() if k!='navigation.ScrollAnywhere'}
        self.assertEqual(len(legacy),27)
        config=(S/'Config.inc').read_text()
        for key in expected:
            self.assertIn('L"'+key+'"',config)
