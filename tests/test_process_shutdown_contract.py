from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'src'


class ProcessShutdownContract(unittest.TestCase):
    def test_static_storage_audit_is_compiled_into_the_mod(self):
        audit = (SRC / 'ProcessShutdownAudit.inc').read_text(encoding='utf-8')
        build = (ROOT / 'build.py').read_text(encoding='utf-8')
        self.assertIn("'ProcessShutdownAudit.inc'", build)
        for name in ('registry', 'local', 'workGate', 'showThreadEpoch', 'bootstrapThread',
                     'xamlReference', 'hostReference', 'showTask', 'rootGetHooks',
                     'rootPut', 'endpointInstance', 'endpointAtom', 'bootstrapStop', 'bootstrapDone'):
            self.assertIn(f'TV3_ASSERT_TRIVIAL_STORAGE({name});', audit)

    def test_no_nontrivial_global_owners_or_std_thread(self):
        texts = [p.read_text(encoding='utf-8') for p in SRC.glob('*')
                 if p.suffix in ('.inc', '.hpp')]
        source = '\n'.join(texts)
        forbidden = (
            r'(?m)^\s*static\s+std::thread\b',
            r'(?m)^\s*static\s+winrt::',
            r'(?m)^\s*static\s+std::(?:vector|map|unordered_map|function|mutex|string|wstring|unique_ptr|shared_ptr|optional|deque|set|thread|jthread|future|promise|condition_variable)\b',
            r'(?m)^\s*static\s+(?:thread_local\s+)?(?:Registry|ThreadState)\s+[A-Za-z_]',
            r'(?m)^\s*thread_local\s+winrt::',
        )
        for pattern in forbidden:
            with self.subTest(pattern=pattern):
                matches = [line for line in source.splitlines()
                           if re.search(pattern, line) and '(' not in line]
                self.assertEqual(matches, [])

    def test_heap_owned_ui_state_is_explicitly_released_on_normal_unload(self):
        runtime = (SRC / 'Runtime.inc').read_text(encoding='utf-8')
        lifecycle = (SRC / 'Lifecycle.inc').read_text(encoding='utf-8')
        self.assertIn('static Registry* registry = nullptr;', runtime)
        self.assertIn('static thread_local ThreadState* local = nullptr;', runtime)
        self.assertIn('delete registry;', lifecycle)
        self.assertIn('DisposeThread(state);', lifecycle)
        self.assertIn('WaitForSingleObject(bootstrapThread, INFINITE)', lifecycle)

    def test_process_exit_contract_is_documented(self):
        doc = (ROOT / 'docs' / 'PROCESS_SHUTDOWN_AUDIT.md').read_text(encoding='utf-8')
        self.assertIn('Wh_ModUninit', doc)
        self.assertIn('loader lock', doc)
        self.assertIn('trivially destructible', doc)


if __name__ == '__main__':
    unittest.main()
