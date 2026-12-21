from pathlib import Path
import sys
import unittest
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
import verify_third_review_evidence as v
from run_native_event_probe import FENCE_MARKER, FINAL_MARKER


def probe():
    lines = ['Native XAML event probe — not Explorer, not Windhawk runtime qualification',
             'Windows: Windows-11-10.0.26300-SP0 | machine: AMD64',
             'SDK: C:\\SDK | compiler: C:\\cl.exe | target: x64']
    lines += [v.digest(ROOT/name)+'  '+name for name in v.SOURCES]
    lines += ['exit_code=0', 'BUILD_PASS exe_sha256='+'a'*64, '$ "C:\\path with spaces\\probe.exe"']
    lines += [f'PASS N0{i} test' for i in range(1, 5)] + [FENCE_MARKER]
    lines += [f'N05 event={i} label_hresult=0x00000000 editor_hresult=0x00000000' for i in range(4)]
    lines += ['PASS N05 test', 'PASS N06 test', 'PASS N07 test', 'PASS N08 test', 'PASS N09 test', 'PASS N10 test', FINAL_MARKER, '', 'exit_code=0', 'RUN_PASS']
    return '\n'.join(lines)+'\n'


def runtime(pid=123):
    prefix = f'13:31:47.215 {pid} explorer.exe  [WH] [local@task-view-desktop-name-fixes] [3856:BeforeShow]: '
    fit = ['READY 3.0.11 xaml=5 host=3 resolve_ms=17', 'SHOW_REQUEST owner=42 epoch=4',
           'FIT label stage=1 chars=5', 'FIT editor stage=1 chars=5']
    end = ['CLEANUP begin owner=42', 'CLEANUP owner=42 callbacks=revoked restored=1',
           'END discovered=2 updateErrors=0 uncleanedThreadStates=0 disposedThreadStates=1 abandonedThreadStates=0']
    return '\n'.join(prefix+x for x in fit+end+fit+end+fit)+'\n'


class ThirdReviewEvidence(unittest.TestCase):
    def test_packaged_identity(self):
        v.check_source(ROOT/(v.MOD+'.wh.cpp'))
        with self.assertRaises(ValueError):
            v.check_source(ROOT/'README.md')

    def test_probe_complete(self):
        self.assertEqual(v.check_probe(probe()), 'a'*64)

    def test_probe_rejects_incomplete_duplicate_stale_and_failed(self):
        p = probe()
        for bad in (p.split('$ ')[0], p.replace(FENCE_MARKER, ''), p.replace('exit_code=0','exit_code=1',1),
                    p.replace('00000000','80004005',1), p.replace(v.digest(ROOT/v.SOURCES[0]), 'b'*64),
                    p.replace('PASS N04 test','PASS N04 test\nPASS N04 test'), p+'FAIL late\n',
                    p+'BUILD_INTERRUPTED: compiler returned STATUS_CONTROL_C_EXIT\n',
                    p+'RUN_PASS\n', p.replace('target: x64','target: arm64')):
            with self.subTest(bad=bad[-130:]), self.assertRaises(ValueError):
                v.check_probe(bad)
        with self.assertRaises(ValueError):
            v.check_probe((ROOT/'docs/WINDOWS_NATIVE_EARLY_FIT_OWNER_2026-12-13.txt').read_text())

    def test_dead_timeout_is_not_a_clean_runtime(self):
        bad = runtime().replace('CLEANUP begin owner=42',
            'CLEANUP DEAD_TIMEOUT owner=42 witnesses=3 abandoned=1 restored=0; delegate quiescence not proven', 1)
        with self.assertRaisesRegex(ValueError, 'Needs manual review'):
            v.check_runtime(bad)

    def test_runtime_complete(self):
        self.assertEqual(v.check_runtime(runtime()), ('123',2,3))

    def test_runtime_empty_dead_is_explicit_and_reconciled(self):
        r = runtime()
        line = r.splitlines()[4]
        empty = line.replace('CLEANUP begin owner=42',
                             'CLEANUP EMPTY_DEAD owner=77 witnesses=0 abandoned=0 restored=1')
        good = r.replace(line, empty+'\n'+line, 1).replace('disposedThreadStates=1','disposedThreadStates=2',1)
        self.assertEqual(v.check_runtime(good), ('123',2,3))
        for bad in (good.replace('witnesses=0','witnesses=1',1),
                    good.replace('abandoned=0','abandoned=1',1),
                    good.replace('owner=77','owner=42',1),
                    good.replace('disposedThreadStates=2','disposedThreadStates=1',1),
                    good.replace('restored=1','restored=0',1),
                    good.replace(empty,empty+'\n'+empty,1)):
            with self.subTest(bad=bad[:500]), self.assertRaises(ValueError):
                v.check_runtime(bad)

    def test_runtime_rejects_missing_or_failed_cycles(self):
        r = runtime()
        for bad in (r.replace('abandonedThreadStates=0','abandonedThreadStates=1',1),
                    r.replace('updateErrors=0','updateErrors=1',1),
                    r.replace('uncleanedThreadStates=0','uncleanedThreadStates=1',1),
                    r.replace(' restored=1',' restored=0',1), r.replace(' abandonedThreadStates=0',''),
                    r.replace('CLEANUP owner=42','CLEANUP owner=43',1),
                    r.replace('FIT editor stage=1 chars=5','unrelated',1),
                    r.replace('xaml=5 host=3','xaml=4 host=3',1),
                    r.replace('123 explorer.exe','456 explorer.exe',1),
                    r.replace('CLEANUP begin owner=42','CLEANUP DEAD owner=42',1),
                    r[:r.rfind('READY')], r+r.splitlines()[4]+'\n', '\n'.join(r.splitlines()[:-1])):
            with self.subTest(bad=bad[-140:]), self.assertRaises(ValueError):
                v.check_runtime(bad)
        with self.assertRaises(ValueError):
            v.check_runtime((ROOT/'docs/WINDOWS_FIRST_FRAME_HOT_ATTACH_2026-12-13.txt').read_text())
