#!/usr/bin/env python3
"""Run portable policies, simulated lifecycle and static contracts; no Windows claims."""
import argparse
import pathlib
import subprocess
import sys
import tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',action='append',help='C++ compiler (repeatable); default g++ and clang++')
p.add_argument('--sanitize',action='store_true',help='Add ASan/UBSan (compiler must support both)')
a=p.parse_args()
def run(argv):
    print('$', ' '.join(map(str,argv)),flush=True)
    subprocess.run(list(map(str,argv)),cwd=ROOT,check=True)
# Verify the exact delivered artifact before tests. Never silently regenerate
# a stale or tampered integrated source: that would hide packaging regressions.
sys.path.insert(0, str(ROOT))
from build import assemble
try:
    actual = (ROOT / 'task-view-desktop-name-fixes.wh.cpp').read_bytes()
    expected = assemble(ROOT / 'src').encode('utf-8')
    if actual != expected:
        raise ValueError('Integrated source differs from modular build; review changes and run build.py explicitly.')
except (OSError, ValueError) as exc:
    p.exit(1, f'FAIL source preflight: {exc}\n')
print('PASS exact integrated source; no files regenerated.', flush=True)
with tempfile.TemporaryDirectory(prefix='tvpro-tests-') as tmp:
    for cc in a.compiler or ['g++','clang++']:
        for source in sorted((ROOT/'tests').glob('*_test.cpp')):
            target=pathlib.Path(tmp)/(source.stem+('.exe' if sys.platform=='win32' else ''))
            flags=['-std=c++23','-O2','-Wall','-Wextra','-Werror','-pthread']
            if a.sanitize: flags+=['-fsanitize=address,undefined','-fno-omit-frame-pointer']
            run([cc,*flags,source,'-o',target]);run([target])
run([sys.executable,'-m','unittest','discover','-s','tests','-p','test_*.py','-v'])
print('PASS portable suite. Windows runtime is outside this runner; see TEST_PLAN.md for the accepted status and regression matrix.')
