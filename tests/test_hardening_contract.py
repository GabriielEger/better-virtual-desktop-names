from pathlib import Path
import json,re
import unittest
S=Path(__file__).resolve().parents[1]/'src'
def src(n):return (S/n).read_text()
def compact(n):return re.sub(r'\s+','',src(n))
class Hardening(unittest.TestCase):
    def test_official_symbols(self):
        expected=json.loads((Path(__file__).with_name('symbol_signatures.json')).read_text())
        for name, signatures in expected.items():
            text=src(name)
            self.assertEqual(text.count('WindhawkUtils::HookSymbols('),1)
            block=text.split('WindhawkUtils::SYMBOL_HOOK hooks[] =',1)[1].split('if (!WindhawkUtils::HookSymbols',1)[0]
            literals=re.findall(r'\{\{((?:\s*L"[^"\n]+")+)\s*\}',block)
            actual=[''.join(re.findall(r'L"([^"\n]+)"',lit)) for lit in literals]
            self.assertEqual(actual,signatures)
            self.assertNotIn('Wh_FindFirstSymbol',text)
        self.assertFalse((S/'SymbolCache.inc').exists())
    def test_bootstrap(self):
        h=compact('Lifecycle.inc')
        self.assertNotIn('LoadLibraryExW',h)
        self.assertIn('WaitForSingleObject(bootstrapStop,delay)',h)
        self.assertIn('WaitForSingleObject(bootstrapThread,INFINITE)',h)
        self.assertIn('tv3hardening::CanActivate',h)
        self.assertIn('GetModuleHandleExW',h)
        self.assertNotIn('XAML_NOT_LOADED',h)
    def test_snapshots(self):
        r=compact('Runtime.inc'); h=compact('Lifecycle.inc')
        self.assertNotIn('ReadConfig()',r)
        self.assertIn('registry->config=config;++generation;',h)
        self.assertIn('nextConfig=registry->config;nextGeneration=generation.load();',r)
        self.assertIn('s.cfg=nextConfig;s.generation=nextGeneration;',r)
    def test_restore_is_truthful(self):
        o=src('Ownership.inc'); r=compact('Runtime.inc')
        self.assertIn('retained for retry',o)
        self.assertIn('s.restored = RestoreThread(s) && s.restored;',src('OwnerEndpoint.inc'))
        self.assertNotIn('item.second.release()',r)
        self.assertIn('winrt::agile_ref<Ref>',src('WeakTarget.inc'))
        self.assertIn('uncleanedThreadStates',src('Lifecycle.inc'))
        self.assertNotIn('retainedNonAgileEntries',src('Lifecycle.inc'))
        self.assertIn('disposedThreadStates',src('Lifecycle.inc'))
    def test_settings(self):
        c=src('Config.inc'); y=src('Settings.yaml'); h=src('Header.inc')
        self.assertNotIn('general.Enabled',c);self.assertNotIn('tv3Debug',c+y)
        self.assertIn('@include         explorer.exe',h);self.assertIn('@architecture    x86-64',h)
if __name__=='__main__':unittest.main()
