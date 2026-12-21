"""Regression tests for the actual single-file source assembly."""
import importlib.util
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('builder', ROOT/'build.py')
builder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(builder)

class AssemblyTests(unittest.TestCase):
    def test_generated_file(self):
        source = builder.assemble(ROOT/'src')
        self.assertEqual(source, (ROOT/'task-view-desktop-name-fixes.wh.cpp').read_text(encoding='utf-8'))
        self.assertEqual(source.count('// SPDX-License-Identifier: GPL-3.0-only'), 1)
    def test_single_file_includes_and_guards(self):
        import re
        source = builder.assemble(ROOT/'src')
        code = source.split('// ==/WindhawkModSettings==', 1)[1]
        includes = list(re.finditer(r'(?m)^#include <[^>]+>$', code))
        self.assertEqual(len(includes), len({m.group() for m in includes}))
        self.assertTrue(all(m.start() < code.index('namespace ') for m in includes))
        self.assertNotRegex(code, r'(?m)^#(?:ifndef|define) TV3_\w+_HPP')
        self.assertIn('#ifndef NOMINMAX', code)
        self.assertIn('#undef GetCurrentTime', code)
        self.assertIn('#ifndef TV3_FIT_ENGINE_HPP', (ROOT/'src/FitEngine.hpp').read_text())
    def test_guard_stripping_preserves_nested_condition(self):
        guard = '#ifndef TV3_TEST_HPP\n#define TV3_TEST_HPP\n#ifdef X\nint x;\n#endif\n#endif\n'
        self.assertEqual(builder.strip_outer_guard(guard, 'test'), '#ifdef X\nint x;\n#endif\n')
        with self.assertRaises(ValueError):
            builder.strip_outer_guard(guard + 'int outside;\n#endif\n', 'test')
    def test_runner_rejects_stale_source_without_rewriting(self):
        with tempfile.TemporaryDirectory() as d:
            project = Path(d) / 'project'
            shutil.copytree(ROOT, project, ignore=shutil.ignore_patterns('__pycache__', '*.pyc', '.git', '_local_archive', 'workspace_dev', 'dist'))
            integrated = project / 'task-view-desktop-name-fixes.wh.cpp'
            damaged = integrated.read_bytes() + b'\n// stale distribution\n'
            integrated.write_bytes(damaged)
            proc = subprocess.run([sys.executable, str(project/'tests/run_tests.py'),
                                   '--compiler', 'must-not-be-invoked'],
                                  capture_output=True, text=True)
            self.assertNotEqual(proc.returncode, 0)
            self.assertIn('FAIL source preflight', proc.stderr)
            self.assertEqual(integrated.read_bytes(), damaged)

    def test_duplicate_definitions_rejected(self):
        for symbol, definition in [
            ('eps', 'static constexpr double eps=.25;'),
            ('Near', 'static bool Near(double a,double b) {return a==b;}'),
            ('Q', 'static double Q(double a) {return a;}'),
            ('stopping', 'static thread_local bool stopping=false;')]:
            with self.subTest(symbol=symbol), tempfile.TemporaryDirectory() as d:
                src = Path(d)/'src'
                shutil.copytree(ROOT/'src', src)
                config = src/'Config.inc'
                config.write_text(config.read_text()+'\n'+definition+'\n')
                with self.assertRaisesRegex(ValueError, symbol):
                    builder.assemble(src)
    def test_wrong_shutdown_type_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            src = Path(d)/'src'
            shutil.copytree(ROOT/'src',src)
            p = src/'Runtime.inc'
            p.write_text(p.read_text().replace('static std::atomic<bool> stopping{false};','static bool stopping=false;'))
            with self.assertRaisesRegex(ValueError, 'atomic shutdown'):
                builder.assemble(src)

if __name__ == '__main__':
    unittest.main()
