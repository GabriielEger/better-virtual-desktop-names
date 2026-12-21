#!/usr/bin/env python3
"""Check submitted log structure for the exact second-review candidate; not a Windows test."""
import argparse
import hashlib
from pathlib import Path
import re
import sys

from run_native_event_probe import FINAL_MARKER, FENCE_MARKER

HISTORICAL_HASHES = {'experimental/native_event_probe.cpp': 'd46f3418bd02a7fe6d8805b57f9067abbe5cb7578cc298f0f24e9299b6770a89', 'experimental/native_event_probe.manifest': '896d02473c776cb3d2217f80b55b6afbd3d029564d0a86011c61e190ab75552d', 'experimental/NativeElementEvents.hpp': 'd19b300eb828789fa423fa3d6360f77114cc3d2138ea9c42803b74446dcbefb2', 'experimental/ElementEvents.hpp': '8651c11f7ae360f971feec599a01d520d69d6b0e32701290451eda79ec8077a3', 'experimental/DeferredEvents.hpp': 'dbbc461e329c95c7fca8a4723aff3c7e0675d523debd776c1d9df959cb52bffc', 'experimental/CallbackWitness.hpp': '4c8ad871568e0b846c4528503825e3f066e2cfc8721b0a9ccb560bfa70f8db8c'}
SOURCES = tuple(HISTORICAL_HASHES)

def validate_probe_output(output, stderr):
    lines = output.splitlines()
    if re.findall(r"^PASS (N\d+)\b", output, re.M) != [f"N{i:02}" for i in range(1,8)] or lines.count(FENCE_MARKER) != 1 or not lines or lines[-1] != FINAL_MARKER or not (output.index("PASS N04") < output.index(FENCE_MARKER) < output.index("PASS N05")) or any(x.startswith("FAIL") for x in lines) or "FAIL" in stderr:
        raise ValueError("Invalid historical seven-case probe output.")

ROOT = Path(__file__).resolve().parents[1]
SOURCE_SHA = '90178d3d8a9b1f7137354d7968ca1de252f327596ce7cb2b6d84fbe96ff31a3f'
MOD = 'task-view-desktop-name-fixes'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check_source(path):
    if digest(path) != SOURCE_SHA:
        raise ValueError('Integrated source differs from the second-review candidate.')


def check_probe(text, root=ROOT):
    lines = text.splitlines()
    if any(line.lstrip().startswith(('FAIL', 'RUN_FAIL', 'BUILD_FAIL', 'NOT_RUN', 'BUILD_NOT_RUN', 'RUN_NOT_RUN')) for line in lines):
        raise ValueError('Probe log contains a failure or NOT_RUN marker.')
    if not any(re.fullmatch(r'Windows: Windows-11-[^|]+\| machine: (?:AMD64|x86_64)', line, re.I) for line in lines) or not any(line.startswith('SDK: ') and line.endswith(' | target: x64') for line in lines):
        raise ValueError('Expected a Windows 11 x64 probe; other environments need manual review.')
    for name in SOURCES:
        found = [m.group(1) for line in lines if (m := re.fullmatch(r'([0-9a-f]{64})  '+re.escape(name), line))]
        if found != [HISTORICAL_HASHES[name]]:
            raise ValueError(f'Probe input hash missing, duplicated or mismatched: {name}')
    builds = [i for i, line in enumerate(lines) if re.fullmatch(r'BUILD_PASS exe_sha256=[0-9a-f]{64}', line)]
    exits = [i for i, line in enumerate(lines) if line.startswith('exit_code=')]
    if (len(builds) != 1 or len(exits) != 2 or lines.count('RUN_PASS') != 1 or
            any(lines[i] != 'exit_code=0' for i in exits)):
        raise ValueError('Probe requires one BUILD_PASS, two zero exits and one RUN_PASS.')
    build, first, last = builds[0], exits[0], exits[1]
    if not first < build < last < lines.index('RUN_PASS') or lines[-1] != 'RUN_PASS':
        raise ValueError('Incomplete or out-of-order probe execution.')
    output = '\n'.join(line for line in lines[build+1:last] if line.strip() and not line.startswith('$ '))
    validate_probe_output(output, '')
    # Readbacks from the actual probe's eight ABI removals, not just the summary.
    results = re.findall(r'^N05 event=(\d+) label_hresult=0x([0-9A-Fa-f]{8}) editor_hresult=0x([0-9A-Fa-f]{8})$', output, re.M)
    if results != [(str(i), '00000000', '00000000') for i in range(4)]:
        raise ValueError('Eight S_OK revocation readbacks required.')
    if lines.count(FINAL_MARKER) != 1:
        raise ValueError('Unexpected duplicate final marker.')
    return lines[build].split('=', 1)[1]


# Windhawk debug log format observed on this project. Keep the original line
# order and use only the local/catalog mod's Explorer PID, not other mods.
LOG = re.compile(r'^\S+\s+(\d+)\s+explorer\.exe\s+\[WH\]\s+\[(?:local@)?'+re.escape(MOD)+r'\].*?: TVPRO (.*)$', re.I)
READY = re.compile(r'READY 3\.0\.11 xaml=(\d+) host=(\d+) resolve_ms=\d+$')
END = re.compile(r'END discovered=(\d+) updateErrors=(\d+) uncleanedThreadStates=(\d+) disposedThreadStates=(\d+) retainedThreadStates=(\d+)$')
RESTORE = re.compile(r'CLEANUP owner=(\d+) callbacks=revoked restored=([01])$')
BEGIN = re.compile(r'CLEANUP begin owner=(\d+)$')


def check_runtime(text):
    events = [(m.group(1), m.group(2)) for line in text.splitlines() if (m := LOG.match(line))]
    if not events:
        raise ValueError('No matching TVPRO Explorer debug lines.')
    pids = {pid for pid, _ in events}
    if len(pids) != 1:
        raise ValueError('Use a fresh log for the two disable/re-enable cycles in a single Explorer PID.')
    active = False
    show = False
    fit = set()
    started = set()
    restored = set()
    cycles = ready = 0
    for _, event in events:
        if event.startswith(('CLEANUP ORPHAN', 'CLEANUP BLOCKED', 'CLEANUP orphan image reference failed',
                             'ENDPOINT class retained', 'ENDPOINT class unregister blocked', 'INACTIVE')):
            raise ValueError('Needs manual review: '+event)
        if m := READY.fullmatch(event):
            if active or m.groups() != ('5', '3'):
                raise ValueError('Unexpected READY sequence/capabilities; review other build manually.')
            active = True
            ready += 1
            show = False
            fit.clear(); started.clear(); restored.clear()
        elif event.startswith('SHOW_REQUEST '):
            if active:
                show = True
        elif active and show and (m := re.match(r'FIT (label|editor) stage=\d+ ', event)):
            fit.add(m.group(1))
        elif m := BEGIN.fullmatch(event):
            if active:
                started.add(m.group(1))
        elif m := RESTORE.fullmatch(event):
            if m.group(2) != '1':
                raise ValueError('Native properties not fully restored: '+event)
            if active:
                restored.add(m.group(1))
        elif event.startswith('END discovered='):
            m = END.fullmatch(event)
            if not m:
                raise ValueError('Incomplete/old END record; retainedThreadStates is required.')
            discovered, errors, uncleaned, disposed, retained = map(int, m.groups())
            if errors or uncleaned or retained:
                raise ValueError('Nonzero cleanup/error counters: '+event)
            if not (active and show and fit == {'label', 'editor'} and discovered and
                    started and started == restored and disposed >= len(restored)):
                raise ValueError('END without complete READY/show/fitting and owner acknowledgments.')
            cycles += 1
            active = False
    if not (cycles >= 2 and ready == cycles+1 and active and show and fit == {'label', 'editor'} and not started and not restored):
        raise ValueError('Need two complete unload cycles and final same-PID READY/show/label+editor fitting.')
    return next(iter(pids)), cycles, ready


def read_log(path):
    data = path.read_bytes()
    if data.startswith((b'\xff\xfe', b'\xfe\xff')):
        return data.decode('utf-16')
    return data.decode('utf-8-sig')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source', type=Path, default=ROOT/(MOD+'.wh.cpp'), help='Exact file used for local installation (default: packaged source)')
    p.add_argument('--probe', required=True, type=Path)
    p.add_argument('--runtime', required=True, type=Path)
    a = p.parse_args()
    try:
        check_source(a.source)
        probe = read_log(a.probe)
        runtime = read_log(a.runtime)
        exe = check_probe(probe)
        pid, cycles, ready = check_runtime(runtime)
    except (ValueError, OSError) as exc:
        p.exit(1, f'REVIEW REQUIRED: {exc}\n')
    print(f'LOG_STRUCTURE_PASS source_sha256={SOURCE_SHA}')
    print(f'Probe: N01–N07 + delivery fence, executable_sha256={exe}')
    print(f'Runtime: PID={pid}, READY={ready}, complete clean cycles={cycles}, final fitting observed')
    print(f'Probe log SHA-256: {digest(a.probe)}; runtime log SHA-256: {digest(a.runtime)}')
    print('Not proof of installation, log authenticity, first frame, input preservation, fault paths or maintainer acceptance. Record actual manual outcomes separately.')


if __name__ == '__main__':
    main()
