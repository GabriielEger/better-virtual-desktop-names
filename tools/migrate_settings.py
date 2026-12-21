#!/usr/bin/env python3
"""Offline conversion of an existing mod's JSON settings; never edits Windhawk."""
import argparse
import json
from pathlib import Path

GROUPS = {'tv3Profile': 'profile', 'tv3CustomLimits': 'customLimits',
          'tv3General': 'general', 'tv3Text': 'text', 'tv3Editor': 'editor'}

def unique(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f'Duplicate key: {key}')
        result[key] = value
    return result

def convert(data):
    if not isinstance(data, dict):
        raise ValueError('Expected a JSON object containing this mod’s settings only.')
    result = {}
    changed = 0
    for key, value in data.items():
        group, sep, child = key.partition('.')
        new_group = GROUPS.get(group, group)
        new = new_group + (sep + child if sep else '')
        if new in result:
            raise ValueError(f'Conflicting legacy and current keys: {new}')
        result[new] = value
        changed += new != key
    # Reject mixed flattened/nested representations of the same setting.
    for key in result:
        group, sep, child = key.partition('.')
        if sep and isinstance(result.get(group), dict) and child in result[group]:
            raise ValueError(f'Conflicting flat and nested setting: {key}')
    return result, changed

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--input',type=Path,required=True,help='Backup JSON copied from this mod’s Advanced settings')
    p.add_argument('--out',type=Path,required=True,help='New JSON file (never overwritten)')
    a=p.parse_args()
    try:
        data=json.loads(a.input.read_text(encoding='utf-8-sig'),object_pairs_hook=unique,
                        parse_constant=lambda x: (_ for _ in ()).throw(ValueError(f'Invalid JSON constant: {x}')))
        result,n=convert(data)
        with a.out.open('x',encoding='utf-8',newline='\n') as f:
            f.write(json.dumps(result,ensure_ascii=False,indent=2,allow_nan=False)+'\n')
    except (ValueError,OSError) as exc:
        p.exit(1,f'MIGRATION NOT WRITTEN: {exc}\n')
    print(f'Converted {n} top-level keys. Input untouched. Review and apply JSON manually in Windhawk.')
if __name__=='__main__':main()
