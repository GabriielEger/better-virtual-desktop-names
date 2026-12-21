#!/usr/bin/env python3
"""Verify and package the reviewed project offline. Does not compile or publish."""
import argparse
import hashlib
import importlib.util
from pathlib import Path
import re
import stat
import zipfile

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = 'MANIFEST.sha256'
ID = 'task-view-desktop-name-fixes'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def inventory(root):
    """Return all distributed files; interpreter caches are not release artifacts."""
    files = {}
    windows_names = set()
    for path in sorted(root.rglob('*')):
        rel = path.relative_to(root)
        if any(part in ('__pycache__', '.git', '_local_archive', 'workspace_dev') for part in rel.parts) or path.suffix in ('.pyc', '.pyo'):
            continue
        if path.is_symlink():
            raise ValueError(f'Symlink not permitted: {rel}')
        if path.is_file() and rel.as_posix() != MANIFEST:
            name = rel.as_posix()
            if '\n' in name or '\r' in name or '\\' in name:
                raise ValueError(f'Invalid release path: {name!r}')
            folded = name.casefold()
            if folded in windows_names:
                raise ValueError(f'Case-insensitive release path collision: {name!r}')
            windows_names.add(folded)
            files[name] = sha(path.read_bytes())
    return files


def manifest_text(files):
    return ''.join(f'{digest}  {name}\n' for name, digest in sorted(files.items()))


def verify(root):
    files = inventory(root)
    manifest = root / MANIFEST
    if not manifest.is_file() or manifest.is_symlink():
        raise ValueError('Manifest missing or not a regular file')
    if manifest.read_bytes() != manifest_text(files).encode('utf-8'):
        raise ValueError('Manifest differs from actual files (missing, extra or modified file)')
    return files


def verify_source(root):
    # Always import the builder belonging to the exact inspected project.
    # A cached module named "build" from another checkout must not be used.
    spec = importlib.util.spec_from_file_location('_tvpro_release_builder', root / 'build.py')
    if spec is None or spec.loader is None:
        raise ValueError('Project builder unavailable')
    builder = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(builder)
    source = builder.assemble(root / 'src')
    if (root / (ID + '.wh.cpp')).read_bytes() != source.encode('utf-8'):
        raise ValueError('Integrated mod differs from deterministic source build')
    if not re.search(r'^// @version\s+3\.0\.11\s*$', source, re.M):
        raise ValueError('Unexpected version for this submission candidate')
    for field, value in (('id', ID), ('author', 'Gabriel Eger'),
                         ('github', 'https://github.com/GabriielEger'), ('license', 'GPL-3.0-only')):
        if re.findall(r'^// @'+field+r'[ \t]+([^\n]+)$', source, re.M) != [value]:
            raise ValueError(f'Unexpected or duplicate confirmed metadata: {field}')


def verify_archive(root, archive):
    files = verify(root)
    files[MANIFEST] = sha((root / MANIFEST).read_bytes())
    expected = {f'{root.name}/{name}': digest for name, digest in files.items()}
    with zipfile.ZipFile(archive) as z:
        names = z.namelist()
        if len(names) != len(set(names)) or set(names) != set(expected):
            raise ValueError('Archive has missing, extra or duplicate members')
        # SHA-256 of the payload alone cannot distinguish a regular file
        # from a symlink or other special member with the same payload.
        for info in z.infolist():
            mode = stat.S_IFMT(info.external_attr >> 16) if info.create_system == 3 else 0
            if (info.is_dir() or info.external_attr & 0x10 or
                    mode not in (0, stat.S_IFREG) or info.flag_bits & 1):
                raise ValueError(f'Archive member is not a regular, unencrypted file: {info.filename}')
        if z.testzip() is not None:
            raise ValueError('Archive CRC verification failed')
        for name, digest in expected.items():
            if sha(z.read(name)) != digest:
                raise ValueError(f'Archive content differs: {name}')
    return len(expected)


def package(root, archive):
    files = verify(root)
    archive = archive.resolve()
    if archive == root or root in archive.parents:
        raise ValueError('Output ZIP must be outside the project directory')
    # Exclusive creation prevents replacing an earlier release accidentally.
    with zipfile.ZipFile(archive, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in sorted([*files, MANIFEST]):
            info = zipfile.ZipInfo(f'{root.name}/{name}', date_time=(2026, 12, 10, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, (root / name).read_bytes(), compresslevel=9)
    return verify_archive(root, archive)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    mode = p.add_mutually_exclusive_group()
    mode.add_argument('--refresh-manifest', action='store_true', help='Maintainer only: regenerate after reviewed changes')
    mode.add_argument('--zip', type=Path, help='Create a new verified ZIP outside the project')
    mode.add_argument('--check-zip', type=Path, help='Verify an existing ZIP against the project')
    a = p.parse_args()
    try:
        verify_source(ROOT)
        if a.refresh_manifest:
            (ROOT / MANIFEST).write_bytes(manifest_text(inventory(ROOT)).encode('utf-8'))
        if a.zip:
            count = package(ROOT, a.zip)
            print(f'PASS: {count} archive members; SHA-256 {sha(a.zip.read_bytes())}')
        elif a.check_zip:
            print(f'PASS: {verify_archive(ROOT, a.check_zip)} archive members')
        else:
            print(f'PASS: {len(verify(ROOT))} files plus manifest; deterministic source matches')
    except (ValueError, OSError, zipfile.BadZipFile) as exc:
        p.error(str(exc))


if __name__ == '__main__':
    main()
