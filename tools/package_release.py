#!/usr/bin/env python3
"""Single deterministic release packager for Better Virtual Desktop Names.

Produces clean dist/ release assets and GNU-canonical SHA256SUMS.txt, then verifies 100% of checksums.
"""
from __future__ import annotations

import argparse
import hashlib
import pathlib
import re
import shutil
import sys
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
MOD_FILE = "task-view-desktop-name-fixes.wh.cpp"

USER_ZIP_FILES = [
    MOD_FILE,
    "README.md",
    "README.pt-BR.md",
    "CHANGELOG.md",
    "LICENSE",
    "SECURITY.md",
]


def sha256_file(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def extract_version() -> str:
    header = (ROOT / "src" / "Header.inc").read_text(encoding="utf-8")
    match = re.search(r"^// @version[ \t]+([0-9]+\.[0-9]+\.[0-9]+)\s*$", header, re.M)
    if not match:
        raise ValueError("Unable to extract // @version from src/Header.inc")
    return match.group(1)


def verify_checksums(dist_dir: pathlib.Path) -> int:
    sums_path = dist_dir / "SHA256SUMS.txt"
    lines = sums_path.read_text(encoding="utf-8").splitlines()
    if not lines:
        raise ValueError("SHA256SUMS.txt is empty")
    for line in lines:
        m = re.fullmatch(r"([0-9a-f]{64})  ([^\r\n/\\]+)", line)
        if not m:
            raise ValueError(f"Non-canonical SHA256SUMS.txt line: {line!r}")
        expected, name = m.groups()
        actual = sha256_file(dist_dir / name)
        if actual != expected:
            raise ValueError(f"Checksum mismatch for {name}: expected {expected}, got {actual}")
    return len(lines)


def build_release(output_dir: pathlib.Path) -> tuple[str, int]:
    sys.path.insert(0, str(ROOT / "tools"))
    import verify_release as vr

    vr.verify_source(ROOT)
    vr.verify(ROOT)

    version = extract_version()
    output_dir = output_dir.resolve()
    output_dir.mkdir(parents=True, exist_ok=True)

    staging = pathlib.Path(tempfile.mkdtemp(prefix="bvdn-release-stage-"))
    try:
        mod_dst = staging / MOD_FILE
        shutil.copy2(ROOT / MOD_FILE, mod_dst)

        zip_name = f"Better_Virtual_Desktop_Names_v{version}_Windhawk.zip"
        zip_dst = staging / zip_name
        prefix = f"Better_Virtual_Desktop_Names_v{version}"
        with zipfile.ZipFile(zip_dst, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
            for rel in sorted(USER_ZIP_FILES):
                src = ROOT / rel
                if not src.is_file():
                    raise FileNotFoundError(f"Missing release member: {rel}")
                arcname = f"{prefix}/{rel}".replace("\\", "/")
                info = zipfile.ZipInfo(arcname, date_time=(2026, 12, 21, 0, 0, 0))
                info.create_system = 3
                info.external_attr = 0o100644 << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                zf.writestr(info, src.read_bytes(), compresslevel=9)

        assets = sorted([mod_dst, zip_dst], key=lambda p: p.name)
        sums_lines = [f"{sha256_file(p)}  {p.name}\n" for p in assets]
        (staging / "SHA256SUMS.txt").write_bytes("".join(sums_lines).encode("utf-8"))

        for p in [*assets, staging / "SHA256SUMS.txt"]:
            shutil.copy2(p, output_dir / p.name)
    finally:
        shutil.rmtree(staging, ignore_errors=True)

    verified = verify_checksums(output_dir)
    return version, verified


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output-dir",
        type=pathlib.Path,
        default=ROOT / "dist",
        help="Destination directory for release assets (default: dist/)",
    )
    args = parser.parse_args()
    version, count = build_release(args.output_dir)
    print(f"[PACKAGE_OK] version=v{version} assets={count} output={args.output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
