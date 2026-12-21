from pathlib import Path
import hashlib
import subprocess
import sys
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from build import PARTS, assemble
from tools import run_native_event_probe as runner
from tools.validate_windows_record import T03_SHA256


class NativeEventPreparation(unittest.TestCase):
    def test_current_probe_sources_and_production_assembly(self):
        source = (ROOT/'task-view-desktop-name-fixes.wh.cpp').read_bytes()
        self.assertEqual(assemble(ROOT/'src').encode(), source)
        # Exact inputs of the revised native probe (Windows NOT_RUN).
        expected = {
            'experimental/native_event_probe.cpp': '28dfc6bb30113e5bd3e17c52de28f2528be64d2588662823aa8b099644ef5adc',
            'experimental/native_event_probe.manifest': '896d02473c776cb3d2217f80b55b6afbd3d029564d0a86011c61e190ab75552d',
            'experimental/NativeElementEvents.hpp': 'f7c6c641525fabb2d7349b96ef640122fa9d287dd97ee697a28885be58ee7da7',
            'experimental/ElementEvents.hpp': '18d3d445541e3ed42f892a72947bb150da8b2d958ea61c05752daeb4b3aca6f4',
            'experimental/DeferredEvents.hpp': 'dbbc461e329c95c7fca8a4723aff3c7e0675d523debd776c1d9df959cb52bffc',
            'experimental/CallbackWitness.hpp': '4c8ad871568e0b846c4528503825e3f066e2cfc8721b0a9ccb560bfa70f8db8c',
            'experimental/NativeListEvents.hpp': '04149caab816b9fb249e7d281a927bff125391bfd113f034cef77d656564c42b',
            'experimental/recovery_probe.inc': '227b1b1d242dd84505f451f0a685cce4d8c290779f5cf2cb0c18a26abd14dfa6',
            'src/RecoveryTransport.inc': 'f8d8ee9d04ac7a5a6c95fd0de5136fb6e53691763cc4ea99e31e4aee925eed97',
            'src/EventRuntimePolicy.hpp': '401323f1994181d7fd24d259f371169655849e769b7d014d171fd5fca4c07596',
        }
        self.assertEqual(set(expected),set(runner.SOURCES))
        for item,digest in expected.items():
            self.assertEqual(hashlib.sha256((ROOT/item).read_bytes()).hexdigest(),digest)
        self.assertIn(b'NativeElementEvents', source)
        self.assertIn(b'CallbackWitness', source)
        self.assertNotIn(b'native_event_probe.cpp', source)
    def test_checked_native_removal_and_lifetime_witness_contract(self):
        code = (ROOT/'experimental/NativeElementEvents.hpp').read_text()
        for symbol in ('remove_Loaded', 'remove_SizeChanged', 'remove_Unloaded',
                       'remove_TextChanged', 'UnregisterPropertyChangedCallback'):
            self.assertIn(symbol, code)
        self.assertIn('return SUCCEEDED(hr)', code)
        self.assertIn('state_->ledger.CanRelease', code)
        self.assertIn('!witnesses_.Live()', code)
        self.assertIn('GetProcessIdOfThread', code)
        self.assertIn('WaitForSingleObject(thread_.get(), 0) == WAIT_TIMEOUT', code)
        self.assertIn('PostMessageW(endpoint, message, 0, 0)', code)
        self.assertNotIn('Wh_SetFunctionHook', code)

    def test_isolated_probe_has_all_native_cases_and_valid_manifest(self):
        code = (ROOT/'experimental/native_event_probe.cpp').read_text()
        for i in range(1, 10):
            self.assertIn(f'PASS N{i:02}', code)
        self.assertIn('PASS N10', (ROOT/'experimental/recovery_probe.inc').read_text())
        self.assertIn('SendMessageW(host->window, kDetach, 0, 0)', code)
        self.assertIn('Snapshot(le) == lCounts', code)
        self.assertIn('early local style write failed', code)
        self.assertIn('early notification after detach', code)
        self.assertIn('DestroyWindow(host->window)', code)
        self.assertNotIn('Wh_SetFunctionHook', code)
        tree = ET.parse(ROOT/'experimental/native_event_probe.manifest')
        self.assertEqual(tree.getroot().attrib['manifestVersion'], '1.0')
        self.assertIsNotNone(tree.find('.//{urn:schemas-microsoft-com:compatibility.v1}maxversiontested'))

    @unittest.skipIf(sys.platform == 'win32', 'Linux/non-Windows rejection only')
    def test_runner_rejects_non_windows_without_creating_evidence(self):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            log = Path(tmp)/'log.txt'
            result = subprocess.run([sys.executable, str(ROOT/'tools/run_native_event_probe.py'),
                                     '--log', str(log)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 2)
            self.assertIn('NOT_RUN', result.stderr)
            self.assertFalse(log.exists())
