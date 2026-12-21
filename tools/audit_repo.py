#!/usr/bin/env python3
"""Deterministic repository hygiene, privacy, version-sync, and workflow audit.

Used both locally and in GitHub Actions (.github/workflows/ci.yml) under strict fail-closed rules.
"""
from __future__ import annotations

import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]

SKIP_DIRS = {".git", "_local_archive", "workspace_dev", "__pycache__", "dist", "release"}
BINARY_EXTS = {".png", ".jpg", ".jpeg", ".webp", ".ico", ".pdf", ".zip", ".exe", ".dll", ".pdb"}

# Self-protected privacy/secret regexes (never match themselves when scanning tools/ or .github/)
PRIVACY_PATTERNS = [
    ("windows_user_path", re.compile(r"C:\\[U]sers\\[A-Za-z0-9._ -]+", re.IGNORECASE)),
    ("onedrive_local_path", re.compile(r"[A-Z]:\\[O]neDrive\\", re.IGNORECASE)),
    ("unix_home_path", re.compile(r"/[h]ome/(?!runner\b)[a-z0-9._-]+/", re.IGNORECASE)),
    ("github_classic_token", re.compile(r"ghp[_][A-Za-z0-9]{20,}")),
    ("github_pat_token", re.compile(r"github[_]pat[_][A-Za-z0-9_]{20,}")),
    ("openai_key", re.compile(r"sk[-]proj[-][A-Za-z0-9_-]{20,}")),
    ("aws_access_key", re.compile(r"AKIA[0-9A-Z]{16}")),
    ("private_key_block", re.compile(r"BEGIN [A-Z0-9 ]*[P]RIVATE KEY")),
]

REQUIRED_FILES = [
    "README.md",
    "README.pt-BR.md",
    "LICENSE",
    "SECURITY.md",
    "AGENTS.md",
    "CHANGELOG.md",
    "build.py",
    "task-view-desktop-name-fixes.wh.cpp",
    "MANIFEST.sha256",
    ".gitignore",
    ".gitattributes",
    ".editorconfig",
    "Publicar-GitHub.cmd",
    "docs/INDEX.md",
    "docs/ROADMAP.md",
    "docs/STATE.json",
    ".github/dependabot.yml",
    ".github/workflows/ci.yml",
    ".github/workflows/release.yml",
    "tools/verify_release.py",
    "tools/package_release.py",
    "Better Virtual Desktop Names Comparison (official image).png",
    "TaskView_Before_original.webp",
    "TaskView_After_original.webp",
]


def extract_ssot_version() -> str:
    header = (ROOT / "src" / "Header.inc").read_text(encoding="utf-8")
    matches = re.findall(r"^// @version[ \t]+([0-9]+\.[0-9]+\.[0-9]+)\s*$", header, re.M)
    if len(matches) != 1:
        raise ValueError(f"Expected exactly one // @version in src/Header.inc, found: {matches}")
    return matches[0]


def check_required_files(version: str) -> list[str]:
    errors: list[str] = []
    for rel in [*REQUIRED_FILES, f"docs/RELEASE_NOTES_v{version}.md"]:
        if not (ROOT / rel).is_file():
            errors.append(f"Missing required file: {rel}")
    return errors


def check_version_sync(version: str) -> list[str]:
    errors: list[str] = []

    state = json.loads((ROOT / "docs" / "STATE.json").read_text(encoding="utf-8"))
    if state.get("version") != version:
        errors.append(f"docs/STATE.json version={state.get('version')!r} != SSOT {version!r}")
    if "last_released_tag" in state:
        errors.append("docs/STATE.json must not contain 'last_released_tag'")

    mod_src = (ROOT / "task-view-desktop-name-fixes.wh.cpp").read_text(encoding="utf-8")
    if not re.search(rf"^// @version[ \t]+{re.escape(version)}\s*$", mod_src, re.M):
        errors.append(f"task-view-desktop-name-fixes.wh.cpp missing // @version {version}")

    changelog = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8")
    if version not in changelog:
        errors.append(f"CHANGELOG.md does not mention version {version}")

    rn_path = ROOT / "docs" / f"RELEASE_NOTES_v{version}.md"
    if rn_path.is_file():
        rn_lines = rn_path.read_text(encoding="utf-8").splitlines()
        if not rn_lines or not rn_lines[0].startswith("# ") or version not in rn_lines[0]:
            errors.append(f"{rn_path.name} first line must be an H1 containing {version}")

    return errors


def check_json_and_yaml() -> list[str]:
    errors: list[str] = []
    for p in sorted(ROOT.rglob("*.json")):
        if any(part in SKIP_DIRS for part in p.parts):
            continue
        try:
            json.loads(p.read_text(encoding="utf-8"))
        except Exception as exc:
            errors.append(f"Invalid JSON {p.relative_to(ROOT)}: {exc}")

    try:
        import yaml  # type: ignore
    except ImportError:
        yaml = None

    for pattern in (".github/workflows/*.yml", ".github/dependabot.yml"):
        for p in sorted(ROOT.glob(pattern)):
            txt = p.read_text(encoding="utf-8")
            if "\t" in txt:
                errors.append(f"Tab indentation in YAML {p.relative_to(ROOT)}")
            if yaml is not None:
                try:
                    yaml.safe_load(txt)
                except Exception as exc:
                    errors.append(f"Invalid YAML {p.relative_to(ROOT)}: {exc}")
    return errors


def check_cmd_hygiene() -> list[str]:
    errors: list[str] = []
    cmd_path = ROOT / "Publicar-GitHub.cmd"
    if not cmd_path.is_file():
        return ["Missing Publicar-GitHub.cmd"]
    raw = cmd_path.read_bytes()
    non_ascii = sum(1 for b in raw if b > 127)
    lone_lf = len(re.findall(rb"(?<!\r)\n", raw))
    if non_ascii:
        errors.append(f"Publicar-GitHub.cmd has {non_ascii} non-ASCII byte(s)")
    if lone_lf:
        errors.append(f"Publicar-GitHub.cmd has {lone_lf} lone LF line ending(s); CRLF required")
    return errors


def check_privacy_and_secrets() -> list[str]:
    errors: list[str] = []
    for p in sorted(ROOT.rglob("*")):
        rel = p.relative_to(ROOT)
        if any(part in SKIP_DIRS for part in rel.parts):
            continue
        if not p.is_file() or p.suffix.lower() in BINARY_EXTS:
            continue
        txt = p.read_text(encoding="utf-8", errors="ignore")
        for label, rx in PRIVACY_PATTERNS:
            if rx.search(txt):
                errors.append(f"Privacy/secret match ({label}) in {rel.as_posix()}")
    return errors


def main() -> int:
    version = extract_ssot_version()
    errors: list[str] = []
    errors.extend(check_required_files(version))
    errors.extend(check_version_sync(version))
    errors.extend(check_json_and_yaml())
    errors.extend(check_cmd_hygiene())
    errors.extend(check_privacy_and_secrets())

    if errors:
        for err in errors:
            print(f"[AUDIT_FAIL] {err}", file=sys.stderr)
        return 1

    print(
        f"[AUDIT_PASS] version={version} required={len(REQUIRED_FILES) + 1} "
        "privacy=0 cmd_ascii_crlf=OK json_yaml=OK"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
