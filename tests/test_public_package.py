from pathlib import Path
import hashlib
import tempfile
import unittest
import zipfile
import sys
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.package_public import create, public_files
from tools.verify_release import ID

class PublicPackage(unittest.TestCase):
    def test_public_contents(self):
        files = public_files(ROOT)
        self.assertEqual(set(files), {ID+'.wh.cpp', 'README.md', 'README.pt-BR.md', 'LICENSE', 'RELEASE_NOTES.md', 'SHA256SUMS.txt'})
        self.assertEqual(files[ID+'.wh.cpp'], (ROOT/(ID+'.wh.cpp')).read_bytes())
        for name in ('README.md', 'README.pt-BR.md'):
            self.assertNotIn(b'(docs/', files[name])
            self.assertNotIn(b'build.py', files[name])
            self.assertNotIn(b'NOT_RUN', files[name])
        for line in files['SHA256SUMS.txt'].decode().splitlines():
            digest, name = line.split('  ',1)
            self.assertEqual(hashlib.sha256(files[name]).hexdigest(),digest)
    def test_verified_reproducible_archive_without_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            a, b = Path(tmp)/'a.zip', Path(tmp)/'b.zip'
            self.assertEqual(create(ROOT,a),create(ROOT,b))
            self.assertEqual(a.read_bytes(),b.read_bytes())
            with zipfile.ZipFile(a) as z:
                self.assertIsNone(z.testzip())
            with self.assertRaises(FileExistsError): create(ROOT,a)
            with self.assertRaises(ValueError): create(ROOT,ROOT/'unexpected.zip')
if __name__=='__main__': unittest.main()
