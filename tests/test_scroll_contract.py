# SPDX-License-Identifier: GPL-3.0-only
"""Static and structural contract tests for SCROLL-01 (SCROLL-P13)."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'src'
MOD = ROOT / 'task-view-desktop-name-fixes.wh.cpp'


class ScrollContract(unittest.TestCase):
    def setUp(self):
        self.mod = MOD.read_text(encoding='utf-8')
        self.settings = (SRC / 'Settings.yaml').read_text(encoding='utf-8')
        self.runtime = (SRC / 'Runtime.inc').read_text(encoding='utf-8')
        self.audit = (SRC / 'ProcessShutdownAudit.inc').read_text(encoding='utf-8')
        self.scroll = (SRC / 'ScrollRuntime.inc').read_text(encoding='utf-8')

    def test_no_global_mouse_or_synthetic_input_hooks(self):
        forbidden = (
            'WH_MOUSE_LL',
            'WH_MOUSE',
            'WH_GETMESSAGE',
            'SendInput',
            'SetWindowSubclass',
        )
        for token in forbidden:
            with self.subTest(forbidden=token):
                self.assertNotIn(token, self.scroll)
                self.assertNotIn(token, self.mod)

    def test_single_file_has_no_scroll_include_guard_leftovers(self):
        self.assertNotIn('TV3_SCROLL_POLICY_HPP', self.mod)
        # Ensure all #include lines remain hoisted at the top block before namespaces
        ns_pos = self.mod.find('namespace tv3events')
        self.assertGreater(ns_pos, 0)
        self.assertNotRegex(self.mod[ns_pos:], re.compile(r'(?m)^\s*#include\b'))

    def test_navigation_setting_is_default_on_and_bilingual(self):
        self.assertRegex(self.settings, re.compile(r'(?m)^- navigation:\s*$'))
        self.assertRegex(self.settings, re.compile(r'(?m)^  - ScrollAnywhere: true\s*$'))
        self.assertIn('$name: Scroll virtual desktops from anywhere in Task View', self.settings)
        self.assertIn('$name:pt-BR: Rolar áreas de trabalho em qualquer parte da Visão de Tarefas', self.settings)
        self.assertNotIn('(experimental)', self.settings)
        self.assertIn('$description:', self.settings)
        self.assertIn('$description:pt-BR:', self.settings)

    def test_dead_owner_witnesses_and_shutdown_audit_cover_scroll(self):
        self.assertIn('LiveScrollWitnesses', self.runtime)
        self.assertIn('DetachScroll', self.runtime)
        self.assertIn('TV3_ASSERT_TRIVIAL_STORAGE(scrollEnabled)', self.audit)
        self.assertIn('TV3_ASSERT_TRIVIAL_STORAGE(scrollTraces)', self.audit)
        self.assertIn('TV3_ASSERT_TRIVIAL_STORAGE(scrollMoveTraces)', self.audit)

    def test_scroll_uses_changeview_and_checked_abi_removal(self):
        self.assertIn('ChangeView(', self.scroll)
        self.assertIn('nullptr, nullptr, false)', self.scroll)
        self.assertIn('SPI_GETWHEELSCROLLLINES', self.scroll)
        self.assertIn('remove_PointerWheelChanged', self.scroll)
        self.assertIn('tv3scroll::EvaluateRoute', self.scroll)
        self.assertIn('tv3scroll::ShouldMarkHandled', self.scroll)


if __name__ == '__main__':
    unittest.main()
