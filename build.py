#!/usr/bin/env python3
"""Deterministic single-file builder; no downloads or external dependencies."""
from pathlib import Path
import re

PARTS = ['Header.inc', 'FitEngine.hpp', 'Profiles.hpp', 'StablePolicy.hpp', 'RenameLimitPolicy.hpp', 'HardeningPolicy.hpp', 'RefinementPolicy.hpp', 'EventRuntimePolicy.hpp', 'ScrollPolicy.hpp', 'Controller.inc', 'Config.inc',
         'Geometry.inc', 'NativeMeasure.inc', 'Ownership.inc', 'WeakTarget.inc', 'RenameLimit.inc', 'Target.inc',
         'Runtime.inc', 'NativeHooks.inc', 'ScrollRuntime.inc', 'OwnerEndpoint.inc', 'RecoveryTransport.inc', 'OwnerCleanup.inc', 'Lifecycle.inc', 'ProcessShutdownAudit.inc']
# Reuse the exact qualified adapter sources; local includes are flattened only.
EVENT_PARTS = ['ElementEvents.hpp', 'DeferredEvents.hpp', 'CallbackWitness.hpp',
               'NativeElementEvents.hpp', 'NativeListEvents.hpp']
# Explicit regression guard for shared namespace definitions which collided in 3.0.0.
# This is not a substitute for a complete C++ compiler.
OWNERS = {
    'eps': ('Geometry.inc', r'^\s*static\s+(?:constexpr\s+)?double\s+eps\s*='),
    'Near': ('Geometry.inc', r'^\s*static\s+bool\s+Near\s*\('),
    'Q': ('Geometry.inc', r'^\s*static\s+double\s+Q\s*\('),
    'stopping': ('Runtime.inc', r'^\s*static\s+(?:thread_local\s+)?(?:std::atomic<bool>|bool)\s+stopping\s*[={;]'),
}

def strip_outer_guard(content, name):
    """Remove only a modular TV3 header's matching outer include guard."""
    match = re.search(r'(?m)^#ifndef (TV3_[A-Z0-9_]+_HPP)\n#define \1\n', content)
    if not match:
        return content
    if content[:match.start()].strip() and any(
            not line.startswith('//') for line in content[:match.start()].strip().splitlines()):
        raise ValueError(f'{name}: unexpected content before include guard')
    if not re.search(r'(?m)^#endif[ \t]*\n?\Z', content):
        raise ValueError(f'{name}: expected final include guard endif')
    body = content[match.end():]
    # Check nesting so a mismatched or non-outer guard is never silently removed.
    depth = 1
    lines = body.splitlines()
    for index, line in enumerate(lines):
        if re.match(r'^\s*#\s*if(?:n?def)?\b', line):
            depth += 1
        elif re.match(r'^\s*#\s*endif\b', line):
            depth -= 1
            if depth == 0 and index != len(lines) - 1:
                raise ValueError(f'{name}: include guard closes early')
    if depth != 0:
        raise ValueError(f'{name}: unbalanced include guard')
    return content[:match.start()] + re.sub(r'(?m)^#endif[ \t]*\n?\Z', '', body)


def assemble(src):
    parts = {name: (src/name).read_text(encoding='utf-8') for name in PARTS}
    # Each standalone module keeps its SPDX header; the amalgamated Windhawk
    # submission has one authoritative SPDX identifier in Header.inc.
    for name in PARTS:
        if name != 'Header.inc':
            parts[name] = re.sub(r'(?m)^// SPDX-License-Identifier: GPL-3\.0-only\s*\n', '', parts[name], count=1)
    for symbol, (owner, pattern) in OWNERS.items():
        definitions = [name for name, content in parts.items()
                       for _ in re.finditer(pattern, content, re.MULTILINE)]
        if definitions != [owner]:
            raise ValueError(f'{symbol}: expected one definition in {owner}; found {definitions}')
    if not re.search(r'^static std::atomic<bool> stopping\{false\};', parts['Runtime.inc'], re.M):
        raise ValueError('stopping must be the shared atomic shutdown flag')
    events = []
    for name in EVENT_PARTS:
        content = (src.parent / 'experimental' / name).read_text(encoding='utf-8')
        content = re.sub(r'(?m)^// SPDX-License-Identifier: GPL-3\.0-only\s*\n', '', content, count=1)
        content = re.sub(r'(?m)^#pragma once\s*\n', '', content)
        content = re.sub(r'(?m)^#include "(?:ElementEvents|DeferredEvents|CallbackWitness|NativeElementEvents)\.hpp"\s*\n', '', content)
        # The same source is still compiled separately in the qualified probe.
        content = content.replace('// Windows-only qualification adapter. NOT linked into the Windhawk mod.', '// Native element-event adapter.')
        content = content.replace('// Portable prototype: deliberately NOT included in the integrated Windhawk mod.', '// Portable owner-thread event token ledger.')
        content = re.sub(r'(?ms)^#ifdef TVPRO_PROBE_DIAGNOSTICS\n.*?^#endif\n', '', content)
        content = re.sub(r'(?ms)^#ifndef NOMINMAX\n#define NOMINMAX\n#endif\n', '', content)
        content = re.sub(r'(?ms)^#ifdef GetCurrentTime\n#undef GetCurrentTime\n#endif\n', '', content)
        events.append(content)
    # The Windows include ordering and macro hygiene in Header.inc are fixed.
    # Append missing unconditional includes to that block, in first-use order.
    # A future conditional include requires explicit review rather than hoisting.
    header = parts['Header.inc'].rstrip() + '\n'
    seen = set(re.findall(r'(?m)^#include <[^>]+>\n', header))
    extra = []
    bodies = []
    for name, body in [*zip(EVENT_PARTS, events),
                       *((name, strip_outer_guard(parts[name], name)) for name in PARTS[1:])]:
        depth = 0
        lines = []
        for line in body.splitlines(keepends=True):
            if re.match(r'^\s*#\s*if(?:n?def)?\b', line):
                depth += 1
            elif re.match(r'^\s*#\s*endif\b', line):
                depth -= 1
            if re.fullmatch(r'#include <[^>]+>\n', line):
                if depth:
                    raise ValueError(f'{name}: conditional include requires manual review')
                if line not in seen:
                    seen.add(line)
                    extra.append(line)
            elif re.match(r'^\s*#\s*include\b', line):
                raise ValueError(f'{name}: unexpected include in flattened module')
            else:
                lines.append(line)
        bodies.append(''.join(lines))
    result = '\n\n'.join([header + ''.join(extra), *bodies]) + '\n' 
    if result.count('/*__SETTINGS__*/') != 1:
        raise ValueError('expected exactly one settings placeholder')
    result = result.replace(' Inlined by build.py for Windhawk\'s single-file compiler.', '')
    result = result.replace('// Inlined by build.py\n', '')
    return result.replace('/*__SETTINGS__*/', (src/'Settings.yaml').read_text(encoding='utf-8').rstrip())

if __name__ == '__main__':
    p = Path(__file__).resolve().parent
    result = assemble(p/'src')
    out = p/'task-view-desktop-name-fixes.wh.cpp'
    out.write_text(result, encoding='utf-8', newline='\n')
    print(out)
