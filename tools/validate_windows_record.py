#!/usr/bin/env python3
"""Validate a separate, completed Windows regression record; never mark tests as passed."""
import argparse
import csv
from collections import Counter
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEMPLATE = ROOT / 'docs' / 'WINDOWS_TEST_RECORD.csv'
TRANSITION03 = ROOT / 'docs' / 'WINDOWS_T03_RECORD.csv'
T03_SHA256 = '0093917d4a3a7cb25134412ddd93fafe591580cad6fa7d0022536a534bcd9cac'
FIELDS = ('id', 'windows_build', 'windhawk', 'ambiente_mods', 'settings',
          'passo', 'esperado', 'observado', 'evidencia', 'status', 'data')
STATES = {'NOT_RUN', 'PASS', 'FAIL', 'BLOCKED', 'NA'}


def read_record(path):
    with Path(path).open(encoding='utf-8-sig', newline='') as f:
        reader = csv.DictReader(f)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError('Unexpected CSV columns; start with the packaged template')
        result = {}
        for row in reader:
            if None in row or any(value is None for value in row.values()):
                raise ValueError('Malformed CSV row')
            key = row['id']
            if not key or key in result:
                raise ValueError(f'Missing or duplicate ID: {key!r}')
            result[key] = row
        return result


def validate(template, record, source_sha256=None):
    expected = read_record(template)
    actual = read_record(record)
    if set(expected) != set(actual):
        raise ValueError(f'ID mismatch; missing={sorted(set(expected)-set(actual))}; extra={sorted(set(actual)-set(expected))}')
    counts = Counter({state: 0 for state in sorted(STATES)})
    for key, row in actual.items():
        for field in ('passo', 'esperado'):
            if row[field] != expected[key][field]:
                raise ValueError(f'{key}: original test criteria changed ({field})')
        status = row['status']
        if status not in STATES:
            raise ValueError(f'{key}: unsupported status {status!r}')
        counts[status] += 1
        if status != 'NOT_RUN':
            required = ['observado', 'data']
            if status in {'PASS', 'FAIL'}:
                required.append('evidencia')
                if not key.startswith('G5-'):
                    required.extend(('windows_build', 'windhawk', 'ambiente_mods', 'settings'))
            if source_sha256 is not None and status in {'PASS', 'FAIL'}:
                # An explicit source identity prevents carrying a verdict to a
                # different integrated artifact by accident; not proof of install.
                hashes = [part.strip() for part in row['settings'].split(';')
                          if part.strip().startswith('source_sha256=')]
                if hashes != [f'source_sha256={source_sha256}']:
                    raise ValueError(f'{key}: source SHA-256 missing, duplicate or mismatched')
            missing = [field for field in required if not row[field].strip()]
            if missing:
                raise ValueError(f'{key}: missing {", ".join(missing)} for {status}')
            try:
                date.fromisoformat(row['data'])
            except ValueError as exc:
                raise ValueError(f'{key}: use YYYY-MM-DD for data') from exc
    return counts


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('record', type=Path)
    p.add_argument('--transition03', action='store_true', help='Validate the focused 10-case T03 gate against its exact source hash')
    p.add_argument('--require-all-pass', action='store_true',
                   help='Fail unless every row is recorded PASS; does not verify evidence authenticity')
    a = p.parse_args()
    try:
        counts = validate(TRANSITION03 if a.transition03 else TEMPLATE, a.record,
                          T03_SHA256 if a.transition03 else None)
    except (ValueError, OSError) as exc:
        p.error(str(exc))
    print('VALID RECORD:', ', '.join(f'{state}={counts[state]}' for state in sorted(STATES)))
    print('Structural validation only; no Windows execution or independent evidence verification.')
    if a.require_all_pass and counts['PASS'] != sum(counts.values()):
        p.exit(1, 'Not all scenarios are recorded PASS.\n')


if __name__ == '__main__':
    main()
