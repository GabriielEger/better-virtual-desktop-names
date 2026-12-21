#!/usr/bin/env python3
"""Create a clean local-installation candidate ZIP; not an official Windhawk submission."""
import argparse
from pathlib import Path
import hashlib
import zipfile
import sys
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.verify_release import verify, verify_source, ID


def public_files(root):
    verify(root)
    verify_source(root)
    files = {name: (root / name).read_bytes() for name in
             (ID + '.wh.cpp', 'LICENSE', 'RELEASE_NOTES.md')}
    for name, suffix in (
        ('README.md', ' · [Advanced settings reference (Portuguese)](docs/SETTINGS_REFERENCE.pt-BR.md)'),
        ('README.pt-BR.md', ' · [Referência avançada de configurações](docs/SETTINGS_REFERENCE.pt-BR.md)')):
        guide = (root / name).read_text(encoding='utf-8')
        if guide.count(suffix) != 1:
            raise ValueError(f'Expected one maintenance reference in {name}')
        files[name] = guide.replace(suffix, '').encode('utf-8')
    files['SHA256SUMS.txt'] = ''.join(
        f'{hashlib.sha256(data).hexdigest()}  {name}\n' for name, data in sorted(files.items())
    ).encode('utf-8')
    return files


def create(root, out):
    root, out = root.resolve(), out.resolve()
    if out == root or root in out.parents:
        raise ValueError('Output must be outside the project directory')
    files = public_files(root)
    with zipfile.ZipFile(out, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name, date_time=(2026, 12, 11, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data, compresslevel=9)
    with zipfile.ZipFile(out) as z:
        if z.testzip() is not None or sorted(z.namelist()) != sorted(files) or any(z.read(name) != data for name, data in files.items()):
            raise ValueError('Public archive verification failed')
    return len(files), hashlib.sha256(out.read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out', required=True, type=Path, help='New ZIP outside the project')
    args = p.parse_args()
    try:
        count, digest = create(ROOT, args.out)
        print(f'PASS public package: {count} files; SHA-256 {digest}')
    except (ValueError, OSError, zipfile.BadZipFile) as exc:
        p.error(str(exc))

if __name__ == '__main__':
    main()
