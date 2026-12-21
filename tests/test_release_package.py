import importlib.util
from pathlib import Path
import tempfile
import stat
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('verify_release', ROOT / 'tools' / 'verify_release.py')
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


class ReleasePackage(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.base = Path(self.tmp.name)
        self.root = self.base / 'project'
        self.root.mkdir()
        (self.root / 'src').mkdir()
        (self.root / 'src' / 'module.hpp').write_bytes(b'example module\n')
        (self.root / 'README.md').write_bytes(b'example documentation\n')
        (self.root / '__pycache__').mkdir()
        (self.root / '__pycache__' / 'cache.pyc').write_bytes(b'ignored')
        self.refresh()

    def refresh(self):
        (self.root / m.MANIFEST).write_bytes(m.manifest_text(m.inventory(self.root)).encode('utf-8'))

    def test_manifest_complete_and_cache_excluded(self):
        self.assertEqual(set(m.verify(self.root)), {'README.md', 'src/module.hpp'})

    def test_manifest_detects_changed_missing_and_extra_files(self):
        file = self.root / 'README.md'
        file.write_bytes(b'changed')
        with self.assertRaises(ValueError):
            m.verify(self.root)
        file.unlink()
        with self.assertRaises(ValueError):
            m.verify(self.root)
        file.write_bytes(b'example documentation\n')
        (self.root / 'untracked.txt').write_bytes(b'extra')
        with self.assertRaises(ValueError):
            m.verify(self.root)

    def test_reproducible_archive_and_no_overwrite(self):
        a, b = self.base / 'a.zip', self.base / 'b.zip'
        self.assertEqual(m.package(self.root, a), 3)
        self.assertEqual(m.package(self.root, b), 3)
        self.assertEqual(a.read_bytes(), b.read_bytes())
        self.assertEqual(m.verify_archive(self.root, a), 3)
        with self.assertRaises(FileExistsError):
            m.package(self.root, a)
        self.assertEqual(a.read_bytes(), b.read_bytes())

    def test_reject_archive_inside_project(self):
        with self.assertRaises(ValueError):
            m.package(self.root, self.root / 'bad.zip')

    def test_archive_extra_and_modified_content(self):
        a = self.base / 'a.zip'
        m.package(self.root, a)
        with zipfile.ZipFile(a, 'a') as z:
            z.writestr('project/untracked.txt', b'extra')
        with self.assertRaises(ValueError):
            m.verify_archive(self.root, a)
        b = self.base / 'b.zip'
        with zipfile.ZipFile(b, 'w') as z:
            for name in [*m.verify(self.root), m.MANIFEST]:
                data = (self.root / name).read_bytes()
                z.writestr(f'project/{name}', b'changed' if name == 'README.md' else data)
        with self.assertRaises(ValueError):
            m.verify_archive(self.root, b)

    def test_archive_rejects_special_members_even_with_matching_payload(self):
        for mode in (stat.S_IFLNK, stat.S_IFIFO, stat.S_IFDIR):
            with self.subTest(mode=mode):
                archive = self.base / f'special-{mode}.zip'
                with zipfile.ZipFile(archive, 'w') as z:
                    for name in [*m.verify(self.root), m.MANIFEST]:
                        info = zipfile.ZipInfo(f'project/{name}')
                        info.create_system = 3
                        info.external_attr = ((mode if name == 'README.md' else stat.S_IFREG) | 0o644) << 16
                        z.writestr(info, (self.root / name).read_bytes())
                with self.assertRaisesRegex(ValueError, 'not a regular'):
                    m.verify_archive(self.root, archive)

    def test_case_insensitive_name_collision(self):
        if (self.root / 'readme.md').exists():
            self.skipTest('Case-insensitive filesystem already prevents collision')
        (self.root / 'readme.md').write_text('collision', encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'collision'):
            m.inventory(self.root)

    def test_real_integrated_source_matches(self):
        m.verify_source(ROOT)


if __name__ == '__main__':
    unittest.main()
