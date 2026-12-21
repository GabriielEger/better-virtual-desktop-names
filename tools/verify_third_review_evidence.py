#!/usr/bin/env python3
"""Check submitted log structure for the exact current review candidate (legacy tool filename); not a Windows test."""
import argparse
import hashlib
from pathlib import Path
import re
import sys

from run_native_event_probe import SOURCES, validate_probe_output, FINAL_MARKER

ROOT = Path(__file__).resolve().parents[1]
SOURCE_SHA = '33a6b3798084679b855c2e077f47aee801aa0b1b1e3cf56457bcddbf5eb71056'
MOD = 'task-view-desktop-name-fixes'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def check_source(path):
    if digest(path) != SOURCE_SHA:
        raise ValueError('Integrated source differs from the current review candidate.')


def check_probe(text, root=ROOT):
    lines = text.splitlines()
    if any(line.lstrip().startswith(('FAIL', 'RUN_FAIL', 'BUILD_FAIL', 'NOT_RUN', 'BUILD_NOT_RUN', 'RUN_NOT_RUN', 'INTERRUPTED', 'BUILD_INTERRUPTED', 'RUN_INTERRUPTED')) for line in lines):
        raise ValueError('Probe log contains a failure or NOT_RUN marker.')
    if not any(re.fullmatch(r'Windows: Windows-11-[^|]+\| machine: (?:AMD64|x86_64)', line, re.I) for line in lines) or not any(line.startswith('SDK: ') and line.endswith(' | target: x64') for line in lines):
        raise ValueError('Expected a Windows 11 x64 probe; other environments need manual review.')
    for name in SOURCES:
        found = [m.group(1) for line in lines if (m := re.fullmatch(r'([0-9a-f]{64})  '+re.escape(name), line))]
        if found != [digest(root/name)]:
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
LOG = re.compile(r'^\S+\s+(\d+)\s+explorer\.exe\s+\[WH\]\s+\[(?:local@)?'+re.escape(MOD)+r'\].*?: (.*)$', re.I)
READY = re.compile(r'READY 3\.0\.11 xaml=(\d+) host=(\d+) resolve_ms=\d+$')
END = re.compile(r'END discovered=(\d+) updateErrors=(\d+) uncleanedThreadStates=(\d+) disposedThreadStates=(\d+) abandonedThreadStates=(\d+)$')
RESTORE = re.compile(r'CLEANUP owner=(\d+) callbacks=revoked restored=([01])$')
BEGIN = re.compile(r'CLEANUP begin owner=(\d+)$')
EMPTY_DEAD = re.compile(r'CLEANUP EMPTY_DEAD owner=(\d+) witnesses=0 abandoned=0 restored=1$')


def check_runtime(text):
    events = [(m.group(1), m.group(2)) for line in text.splitlines() if (m := LOG.match(line))]
    if not events:
        raise ValueError('No matching Explorer debug lines.')
    pids = {pid for pid, _ in events}
    if len(pids) != 1:
        raise ValueError('Use a fresh log for the two disable/re-enable cycles in a single Explorer PID.')
    active = False
    show = False
    fit = set()
    started = set()
    restored = set()
    empty_dead = set()
    cycles = ready = 0
    for _, event in events:
        if event.startswith(('CLEANUP DEAD', 'CLEANUP BLOCKED', 'CLEANUP temporary recovery hook removal blocked',
                             'ENDPOINT class retained', 'ENDPOINT class unregister blocked', 'ENDPOINT creation failed', 'INACTIVE')):
            raise ValueError('Needs manual review: '+event)
        if m := READY.fullmatch(event):
            if active or m.groups() != ('5', '3'):
                raise ValueError('Unexpected READY sequence/capabilities; review other build manually.')
            active = True
            ready += 1
            show = False
            fit.clear(); started.clear(); restored.clear(); empty_dead.clear()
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
        elif event.startswith('CLEANUP EMPTY_DEAD'):
            m = EMPTY_DEAD.fullmatch(event)
            if not m or not active or m.group(1) in empty_dead:
                raise ValueError('Invalid or duplicated empty-dead owner classification: '+event)
            empty_dead.add(m.group(1))
        elif event.startswith('END discovered='):
            m = END.fullmatch(event)
            if not m:
                raise ValueError('Incomplete/old END record; abandonedThreadStates is required.')
            discovered, errors, uncleaned, disposed, retained = map(int, m.groups())
            if errors or uncleaned or retained:
                raise ValueError('Nonzero cleanup/error counters: '+event)
            if not (active and show and fit == {'label', 'editor'} and discovered and
                    started and started == restored and not (started & empty_dead) and
                    disposed == len(restored) + len(empty_dead)):
                raise ValueError('END without complete READY/show/fitting and owner acknowledgments.')
            cycles += 1
            active = False
    if not (cycles >= 2 and ready == cycles+1 and active and show and fit == {'label', 'editor'} and not started and not restored and not empty_dead):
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
    print(f'Probe: N01–N10 + delivery fence, executable_sha256={exe}')
    print(f'Runtime: PID={pid}, READY={ready}, complete clean cycles={cycles}, final fitting observed')
    print(f'Probe log SHA-256: {digest(a.probe)}; runtime log SHA-256: {digest(a.runtime)}')
    print('Not proof of installation, log authenticity, first frame, input preservation, fault paths or maintainer acceptance. Record actual manual outcomes separately.')


if __name__ == '__main__':
    main()
