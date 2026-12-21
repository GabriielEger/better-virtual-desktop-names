from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
SETTINGS = ROOT / 'src' / 'Settings.yaml'


class SettingsUX(unittest.TestCase):
    def setUp(self):
        self.text = SETTINGS.read_text(encoding='utf-8')

    def test_user_copy_does_not_introduce_unquoted_yaml_mapping(self):
        for line in self.text.splitlines():
            m = re.match(r'^\s+\$(?:name|description)(?::pt-BR)?: (.*)$', line)
            if m and not m[1].startswith(('"', "'")):
                self.assertNotIn(': ', m[1], line)

    def test_new_windhawk_annotations_are_legacy_marked(self):
        allowed = ('format', 'float', 'dynamicSelect', 'min', 'max', 'showIf', 'hideIf')
        for line_no, line in enumerate(self.text.splitlines(), 1):
            if re.match(r'^\s+\$(?:' + '|'.join(allowed) + r')\s*:', line):
                self.fail(f'Unmarked Windhawk 2.0 annotation at line {line_no}: {line}')
        self.assertIn('#! $float: true', self.text)
        self.assertIn('#! $showIf:', self.text)
        self.assertIn('#! $hideIf:', self.text)

    def test_decimal_defaults_remain_strings_for_1_7_3_fallback(self):
        expected = {
            'NormalFont': '"0"',
            'SingleReduction': '"10"',
            'WrapReduction': '"15"',
            'MinFont': '"11"',
            'Step': '"0.25"',
            'Reduction': '"12.5"',
        }
        for key, default in expected.items():
            with self.subTest(key=key):
                self.assertRegex(self.text, re.compile(rf'^\s+- {key}: {re.escape(default)}$', re.M))
                self.assertRegex(self.text, re.compile(r'^\s+#! \$float: true$', re.M))

    def test_decimal_controls_have_explicit_bounds(self):
        expected = {
            'NormalFont': ('0', '32'),
            'SingleReduction': ('0', '40'),
            'WrapReduction': ('0', '40'),
            'MinFont': ('6', '32'),
            'Step': ('0.25', '2'),
            'Reduction': ('0', '40'),
        }
        for key, (low, high) in expected.items():
            with self.subTest(key=key):
                match = re.search(
                    rf'(?ms)^\s+- {key}:.*?(?=^\s+- [A-Za-z]+:|\Z)',
                    self.text,
                )
                self.assertIsNotNone(match)
                self.assertIn(f'#! $min: {low}', match.group())
                self.assertIn(f'#! $max: {high}', match.group())

    def test_only_contextually_irrelevant_controls_are_hidden(self):
        self.assertIn('#! $showIf: {profile: custom}', self.text)
        self.assertIn('#! $hideIf: {profile: width}', self.text)
        self.assertIn('#! $showIf: {ExtendLimit: true}', self.text)
        self.assertIn('#! $showIf: {Shrink: true}', self.text)


if __name__ == '__main__':
    unittest.main()
