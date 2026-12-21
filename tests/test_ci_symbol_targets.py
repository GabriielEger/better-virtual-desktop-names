"""Regression for PR #8629: explicit targets, architecture declaration broadened; runtime not asserted."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

class CISymbolTargets(unittest.TestCase):
    def test_explicit_target_annotations(self):
        source = (ROOT / 'task-view-desktop-name-fixes.wh.cpp').read_text(encoding='utf-8')
        lines = source.splitlines()
        blocks = [(i, m.group(1)) for i, line in enumerate(lines)
                  if (m := re.match(r'^\s*WindhawkUtils::SYMBOL_HOOK\s+(\w+)', line))]
        self.assertEqual(len(blocks), 2)
        for (i, name), module in zip(blocks, ('Windows.UI.Xaml.dll', 'twinui.pcshell.dll')):
            self.assertIsNone(re.fullmatch(r'(.*?)_?(exe|dll|cpl)_?hooks?', name, re.I))
            self.assertEqual(lines[i-1].strip(), '// ' + module)
        lifecycle = (ROOT / 'src/Lifecycle.inc').read_text(encoding='utf-8')
        for module, ref, install in [('Windows.UI.Xaml.dll', 'xamlReference', 'InstallXaml'),
                                     ('twinui.pcshell.dll', 'hostReference', 'InstallHost')]:
            local_ref = ref.removesuffix('Reference')
            self.assertRegex(lifecycle, rf'GetModuleHandleExW\(0,\s*L"{re.escape(module)}",\s*&{local_ref}\)')
            self.assertIn(f'{ref} = {local_ref};', lifecycle)
            self.assertIn(f'{install}({ref})', lifecycle)

    def test_architecture_scope_preserved(self):
        header = (ROOT / 'src/Header.inc').read_text(encoding='utf-8')
        self.assertEqual(re.findall(r'^// @architecture\s+(\S+)', header, re.M), ['x86-64'])
        self.assertEqual(re.findall(r'^// @include\s+(\S+)', header, re.M), ['explorer.exe'])
