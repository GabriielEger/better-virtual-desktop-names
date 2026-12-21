from pathlib import Path
import csv
import hashlib
import tempfile
import unittest
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
from tools import validate_windows_record as v
from build import assemble, PARTS

class EventPreparation(unittest.TestCase):
    def test_qualified_ledger_integrated_in_single_source(self):
        source=(ROOT/'task-view-desktop-name-fixes.wh.cpp').read_bytes()
        self.assertNotEqual(hashlib.sha256(source).hexdigest(),v.T03_SHA256)
        self.assertEqual(assemble(ROOT/'src').encode(),source)
        self.assertIn(b'class ElementEvents',source)
        self.assertIn(b'NativeElementEvents',source)
        self.assertNotIn(b'#include "ElementEvents.hpp"',source)
    def test_gate_template(self):
        self.assertEqual(v.validate(v.TRANSITION03,v.TRANSITION03,v.T03_SHA256)['NOT_RUN'],10)
    def test_gate_pass_needs_exact_unique_hash_and_evidence(self):
        rows=list(v.read_record(v.TRANSITION03).values())
        rows[0].update(status='PASS',windows_build='synthetic',windhawk='synthetic',ambiente_mods='synthetic',observado='synthetic',evidencia='synthetic',data='2026-12-11')
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'record.csv'
            def write():
                with p.open('w',encoding='utf-8',newline='') as f:
                    w=csv.DictWriter(f,fieldnames=v.FIELDS);w.writeheader();w.writerows(rows)
                return v.validate(v.TRANSITION03,p,v.T03_SHA256)
            for bad in ('', 'source_sha256=bad', f'source_sha256={v.T03_SHA256}; source_sha256=bad'):
                rows[0]['settings']=bad
                with self.assertRaisesRegex(ValueError,'source SHA-256'):write()
            rows[0]['settings']=f'profile=Adaptive; source_sha256={v.T03_SHA256}'
            self.assertEqual(write()['PASS'],1)
            rows[0]['evidencia']=''
            with self.assertRaisesRegex(ValueError,'missing'):write()
