import importlib.util
import unittest
import subprocess, sys, tempfile, shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('submission',ROOT/'tools/prepare_submission.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
URL='https://i.imgur.com/test-image.png'  # Synthetic test fixture, never release evidence.
MARKER=f'![{m.REAL_IMAGE_ALT}]({URL})'
class Submission(unittest.TestCase):
    def setUp(self):
        self.src=(ROOT/(m.ID+'.wh.cpp')).read_text(encoding='utf-8')
        self.canonical=self.src
        self.src=self.src.replace(f'![{m.ART_ALT}]({m.ART_URL})','')
        self.ready=self.src.replace('# Better Virtual Desktop Names\n','# Better Virtual Desktop Names\n\n'+MARKER+'\n',1)
    def test_export_is_identical(self):
        self.assertEqual(m.render(self.ready,m.GITHUB_USER,m.AUTHOR,URL),self.ready)
    def test_confirmed_identity(self):
        self.assertIn('// @author          Gabriel Eger',self.src)
        self.assertIn('// @github          https://github.com/GabriielEger',self.src)
    def test_reject_invalid(self):
        for login in ['','-abc','abc-','a--b','http://a','a\nb','example','a'*40,'OtherUser']:
            with self.subTest(login=login),self.assertRaises(ValueError):m.render(self.ready,login,m.AUTHOR,URL)
        for author in ['Display name','bad\n// @id different','bad\u2028name','Bad'+chr(92)]:
            with self.subTest(author=author),self.assertRaises(ValueError):m.render(self.ready,m.GITHUB_USER,author,URL)
        for broken in [self.ready.replace('GPL-3.0-only','MIT'),self.ready.replace('// @github          ','// @github          https://github.com/Other\n// @github          '),self.ready.replace(m.ID,'wrong-id')]:
            with self.assertRaises(ValueError):m.render(broken,m.GITHUB_USER,m.AUTHOR,URL)
    def test_screenshot_must_be_canonical(self):
        # Future real screenshot may already have been added to the release.
        without_fixture=self.src.replace(MARKER,'')
        with self.assertRaisesRegex(ValueError,'First add the real screenshot'):
            m.render(without_fixture,m.GITHUB_USER,m.AUTHOR,URL)
        with self.assertRaises(ValueError):m.render(self.ready.replace(MARKER,MARKER+'\n'+MARKER),m.GITHUB_USER,m.AUTHOR,URL)
    def test_screenshot_invalid_urls(self):
        for url in [None,'http://i.imgur.com/a.png','https://imgur.com/a.png','https://i.imgur.com.evil.invalid/a.png','https://i.imgur.com@evil.invalid/a.png','https://i.imgur.com/a.png?secret=123','https://i.imgur.com/a.png#fragment','https://i.imgur.com/a).png','https://i.imgur.com/a*/b.png','https://i.imgur.com/not-an-image','https://i.imgur.com/a.png\n']:
            with self.subTest(url=url),self.assertRaises(ValueError):m.validate_screenshot(url)
        self.assertEqual(m.validate_screenshot('https://raw.githubusercontent.com/owner/repo/main/image.png'),'https://raw.githubusercontent.com/owner/repo/main/image.png')
    def test_art_is_not_real_evidence(self):
        with self.assertRaisesRegex(ValueError,'Illustrative artwork'):
            m.render(self.canonical,m.GITHUB_USER,m.AUTHOR,m.ART_URL)
    def test_illustrative_draft_explicit_and_disclosed(self):
        self.assertEqual(m.render(self.canonical,m.GITHUB_USER,m.AUTHOR,m.ART_URL,allow_illustrative_draft=True),self.canonical)
        for broken in [self.canonical.replace(m.ART_DISCLOSURE,''), self.canonical.replace(m.ART_ALT,'Real screenshot')]:
            with self.assertRaises(ValueError):m.render(broken,m.GITHUB_USER,m.AUTHOR,m.ART_URL,allow_illustrative_draft=True)
    def test_reject_art_alongside_real_screenshot(self):
        mixed=self.ready.replace(MARKER,MARKER+"\n![Artwork]("+m.ART_URL+")")
        with self.assertRaisesRegex(ValueError,"Illustrative artwork must be disclosed"):
            m.render(mixed,m.GITHUB_USER,m.AUTHOR,URL)
    def test_disclosed_art_after_real_screenshot(self):
        mixed=self.canonical.replace('# Better Virtual Desktop Names\n','# Better Virtual Desktop Names\n\n'+MARKER+'\n',1)
        self.assertEqual(m.render(mixed,m.GITHUB_USER,m.AUTHOR,URL),mixed)
        with self.assertRaises(ValueError):
            m.render(mixed.replace(MARKER,'').replace(m.ART_DISCLOSURE,m.ART_DISCLOSURE+'\n'+MARKER),m.GITHUB_USER,m.AUTHOR,URL)
    def test_real_pair_before_disclosed_art(self):
        after='https://i.imgur.com/test-after.png'
        pair=f'![{m.BEFORE_ALT}]({URL})\n![{m.AFTER_ALT}]({after})'
        source=self.canonical.replace('# Better Virtual Desktop Names\n','# Better Virtual Desktop Names\n\n'+pair+'\n',1)
        self.assertEqual(m.render(source,m.GITHUB_USER,m.AUTHOR,URL,screenshot_after_url=after),source)
        for wrong in (URL,m.ART_URL):
            with self.assertRaises(ValueError):m.render(source,m.GITHUB_USER,m.AUTHOR,URL,screenshot_after_url=wrong)
        with self.assertRaises(ValueError):m.render(source.replace(pair,'\n'.join(reversed(pair.splitlines()))),m.GITHUB_USER,m.AUTHOR,URL,screenshot_after_url=after)
    def test_cli_requires_evidence_and_never_overwrites(self):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)/'draft'; project=Path(tmp)/'project'
            shutil.copytree(ROOT,project,ignore=shutil.ignore_patterns('__pycache__','*.pyc','.git','_local_archive','workspace_dev','dist'))
            def run(*args):return subprocess.run([sys.executable,*map(str,args)],cwd=project,capture_output=True,text=True)
            base=['tools/prepare_submission.py','--github-user',m.GITHUB_USER,'--author',m.AUTHOR,'--out',out,'--confirm-license']
            self.assertNotEqual(run(*base).returncode,0);self.assertFalse(out.exists())
            args=base+['--screenshot-url',URL]
            header=project/'src/Header.inc'; orig=header.read_text(encoding='utf-8').replace(MARKER,'').replace(f'![{m.ART_ALT}]({m.ART_URL})','')
            header.write_text(orig,encoding='utf-8');self.assertEqual(run('build.py').returncode,0);self.assertEqual(run('tools/verify_release.py','--refresh-manifest').returncode,0)
            self.assertNotEqual(run(*args).returncode,0);self.assertFalse(out.exists())
            header.write_text(orig.replace('# Better Virtual Desktop Names\n','# Better Virtual Desktop Names\n\n'+MARKER+'\n',1),encoding='utf-8')
            self.assertEqual(run('build.py').returncode,0);self.assertEqual(run('tools/verify_release.py','--refresh-manifest').returncode,0)
            proc=run(*args);self.assertEqual(proc.returncode,0,proc.stderr)
            file=out/'mods'/(m.ID+'.wh.cpp'); content=file.read_bytes()
            self.assertEqual(content,(project/(m.ID+'.wh.cpp')).read_bytes())
            self.assertEqual([p for p in out.rglob('*') if p.is_file()],[file])
            self.assertNotEqual(run(*args).returncode,0);self.assertEqual(file.read_bytes(),content)
            (project/'README.md').write_text('unreviewed change',encoding='utf-8')
            other=Path(tmp)/'tampered-draft'; proc=run(*[other if v==out else v for v in args]);self.assertNotEqual(proc.returncode,0);self.assertIn('Manifest differs',proc.stderr);self.assertFalse(other.exists())
    def test_cli_requires_license(self):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)/'draft';proc=subprocess.run([sys.executable,str(ROOT/'tools/prepare_submission.py'),'--github-user',m.GITHUB_USER,'--author',m.AUTHOR,'--screenshot-url',URL,'--out',str(out)],capture_output=True,text=True)
            self.assertNotEqual(proc.returncode,0);self.assertFalse(out.exists());self.assertIn('explicitly confirm',proc.stderr)
if __name__=='__main__':unittest.main()
