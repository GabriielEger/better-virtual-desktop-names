import csv
import importlib.util
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('record_validator', ROOT/'tools/validate_windows_record.py')
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


class WindowsRecord(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)/'record.csv'
        self.rows = list(m.read_record(m.TEMPLATE).values())

    def write(self):
        with self.path.open('w', encoding='utf-8-sig', newline='') as f:
            w = csv.DictWriter(f, fieldnames=m.FIELDS)
            w.writeheader()
            w.writerows(self.rows)
        return m.validate(m.TEMPLATE, self.path)

    def test_unexecuted_baseline(self):
        self.assertEqual(self.write()['NOT_RUN'], 56)
        self.assertEqual(self.write()['PASS'], 0)

    def test_actual_pass_requires_fields(self):
        self.rows[0]['status'] = 'PASS'
        with self.assertRaisesRegex(ValueError, 'missing'):
            self.write()
        self.rows[0].update(windows_build='example build', windhawk='example version', ambiente_mods='clean', settings='defaults', observado='example outcome', evidencia='example log', data='2026-12-10')
        self.assertEqual(self.write()['PASS'], 1)

    def test_does_not_allow_deleting_test(self):
        self.rows.pop()
        with self.assertRaisesRegex(ValueError, 'ID mismatch'):
            self.write()

    def test_does_not_allow_duplicate_or_changed_criteria(self):
        self.rows.append(self.rows[0])
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            self.write()
        self.rows.pop()
        self.rows[0]['esperado'] = 'anything'
        with self.assertRaisesRegex(ValueError, 'criteria changed'):
            self.write()

    def test_blocked_requires_reason_and_date(self):
        self.rows[0]['status'] = 'BLOCKED'
        with self.assertRaises(ValueError):
            self.write()
        self.rows[0].update(observado='example reason', data='2026-12-10')
        self.assertEqual(self.write()['BLOCKED'], 1)
        self.rows[0]['data'] = 'unknown'
        with self.assertRaisesRegex(ValueError, 'YYYY-MM-DD'):
            self.write()

    def test_invalid_status(self):
        self.rows[0]['status'] = 'APPROVED_BY_ASSUMPTION'
        with self.assertRaisesRegex(ValueError, 'unsupported status'):
            self.write()
