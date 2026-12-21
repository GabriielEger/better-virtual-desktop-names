#!/usr/bin/env python3
"""Build/run isolated Windows XAML event probe with MSVC/SDK; never targets Explorer."""
import argparse
import hashlib
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ('experimental/native_event_probe.cpp', 'experimental/native_event_probe.manifest',
           'experimental/NativeElementEvents.hpp', 'experimental/ElementEvents.hpp',
           'experimental/DeferredEvents.hpp', 'experimental/CallbackWitness.hpp',
           'experimental/NativeListEvents.hpp', 'experimental/recovery_probe.inc',
           'src/RecoveryTransport.inc', 'src/EventRuntimePolicy.hpp')


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sdk_include(env):
    sdk = env.get('WINDOWSSDKDIR')
    version = env.get('WINDOWSSDKVERSION', '').strip('\\/')
    if not sdk or not version:
        raise RuntimeError('Open a Visual Studio Developer Command Prompt with a Windows SDK.')
    include = Path(sdk) / 'Include' / version / 'cppwinrt'
    if not (include / 'winrt' / 'Windows.UI.Xaml.h').is_file():
        raise RuntimeError(f'C++/WinRT SDK headers not found: {include}')
    return include


def native_arch(env):
    machine = (env.get('PROCESSOR_ARCHITEW6432') or
               env.get('PROCESSOR_ARCHITECTURE') or platform.machine()).lower()
    arch = {'amd64': 'x64', 'x86_64': 'x64', 'arm64': 'arm64', 'aarch64': 'arm64'}.get(machine)
    if not arch:
        raise RuntimeError(f'Unsupported qualification host architecture: {machine}')
    return arch


def parse_environment(text):
    # SET can emit pseudo variables such as =C:=C:\\dir; skip these.
    env = {}
    for line in text.splitlines():
        key, sep, value = line.partition('=')
        if sep and key and not key.isspace():
            env[key] = value
    return {key.upper(): value for key, value in env.items()}



def toolchain(env):
    env = {key.upper(): value for key, value in env.items()}
    arch = native_arch(env)
    def ready(e):
        if e.get('VSCMD_ARG_TGT_ARCH', '').lower() != arch:
            return None
        compiler = shutil.which('cl.exe', path=e.get('PATH', ''))
        if not compiler:
            return None
        try:
            return compiler, sdk_include(e)
        except RuntimeError:
            return None

    selected = ready(env)
    if selected:
        return env, *selected, arch, 'existing native developer environment'
    roots = [env.get('PROGRAMFILES(X86)'), env.get('PROGRAMFILES')]
    candidates = [Path(r) / 'Microsoft Visual Studio' / 'Installer' / 'vswhere.exe'
                  for r in roots if r]
    vswhere = next((p for p in candidates if p.is_file()), None)
    if vswhere is None:
        raise RuntimeError('Visual Studio Installer/vswhere not found. Install MSVC C++ Build Tools and a Windows SDK, or use a native Developer Command Prompt.')
    component = ('Microsoft.VisualStudio.Component.VC.Tools.ARM64' if arch == 'arm64'
                 else 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64')
    # Use installed toolchains only. Do not download or install anything.
    found = subprocess.run([str(vswhere), '-products', '*', '-requires', component,
                            '-sort', '-property', 'installationPath', '-utf8'],
                           capture_output=True, timeout=20, check=False, env=env)
    if found.returncode:
        raise RuntimeError(f'vswhere failed: exit_code={found.returncode}')
    for installation in found.stdout.decode('utf-8-sig', errors='strict').splitlines():
        devcmd = Path(installation.strip()) / 'Common7' / 'Tools' / 'VsDevCmd.bat'
        if not devcmd.is_file() or any(c in str(devcmd) for c in ('%', '"', '\r', '\n')):
            continue
        # Pass a verified installed path through an environment variable rather
        # than interpolating it into executable shell syntax. Delayed expansion
        # is disabled; no user-supplied command string or script is executed.
        child = dict(env, TVPRO_VSDEVCMD=str(devcmd))
        systemroot = env.get('SYSTEMROOT', r'C:\Windows')
        cmd = str(Path(systemroot) / 'System32' / 'cmd.exe')
        # Use cmd Unicode output so SDK paths with non-ASCII characters survive.
        command = f'call "%TVPRO_VSDEVCMD%" -no_logo -arch={arch} -host_arch={arch} >nul && set'
        result = subprocess.run(f'"{cmd}" /d /u /v:off /c {command}', executable=cmd,
                                capture_output=True, timeout=60, check=False, env=child)
        if result.returncode:
            continue
        discovered = parse_environment(result.stdout.decode('utf-16-le', errors='strict'))
        selected = ready(discovered)
        if selected:
            return discovered, *selected, arch, str(devcmd)
    raise RuntimeError(f'No installed native {arch} MSVC + C++/WinRT SDK combination was found.')


FENCE_MARKER = 'PASS delivery fence while delegates retained'
FINAL_MARKER = 'PASS NATIVE EVENT PROBE (isolated process only; NOT Explorer qualification)'
# NTSTATUS returned by a Windows child process interrupted by Ctrl+C. Keep it
# distinct from a compiler diagnostic/build failure: no executable was qualified.
STATUS_CONTROL_C_EXIT = 0xC000013A

def is_control_c_exit(code):
    return code is not None and (int(code) & 0xFFFFFFFF) == STATUS_CONTROL_C_EXIT


def validate_probe_output(stdout, stderr):
    """A zero exit code alone is insufficient evidence for all ten cases."""
    lines = stdout.splitlines()
    cases = [m.group(1) for line in lines
             if (m := re.match(r'^PASS (N(?:0[1-9]|10))(?: |$)', line))]
    if cases != [f'N{i:02}' for i in range(1,11)]:
        raise ValueError(f'Expected exactly the ten current qualification cases; observed {cases}')
    if lines.count(FENCE_MARKER) != 1 or not (next(i for i, line in enumerate(lines) if line.startswith('PASS N04')) < lines.index(FENCE_MARKER) < next(i for i, line in enumerate(lines) if line.startswith('PASS N05'))):
        raise ValueError('Missing, duplicate or misplaced delivery-fence marker')
    if lines.count(FINAL_MARKER) != 1 or not lines or lines[-1] != FINAL_MARKER:
        raise ValueError('Missing, duplicate or misplaced final probe marker')
    if any(line.lstrip().startswith('FAIL') for line in (stdout + '\n' + stderr).splitlines()):
        raise ValueError('Probe output contains a failure marker')


def execute(args, cwd, timeout, log, env):
    print('$', subprocess.list2cmdline([str(a) for a in args]), file=log, flush=True)
    try:
        result = subprocess.run([str(a) for a in args], cwd=cwd, capture_output=True,
                                timeout=timeout, check=False, env=env)
    except subprocess.TimeoutExpired as exc:
        for data in (exc.stdout, exc.stderr):
            if data:
                print(data.decode(errors='replace'), file=log, flush=True)
        print(f'FAIL timeout after {timeout}s (isolated process only)', file=log, flush=True)
        return 124, '', ''
    except OSError as exc:
        print(f'FAIL process could not start: {exc}', file=log, flush=True)
        return 126, '', ''
    for data in (result.stdout, result.stderr):
        if data:
            print(data.decode(errors='replace'), file=log, flush=True)
    print(f'exit_code={result.returncode}', file=log, flush=True)
    return result.returncode, result.stdout.decode(errors='replace'), result.stderr.decode(errors='replace')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--log', type=Path, help='New log outside project; no overwrite (default: unique TEMP directory)')
    parser.add_argument('--build-only', action='store_true', help='Compile/link, do not run the EXE')
    a = parser.parse_args()
    if sys.platform != 'win32':
        parser.exit(2, 'NOT_RUN: native Windows SDK and XAML runtime required.\n')
    logpath = (a.log.resolve() if a.log else
               Path(tempfile.mkdtemp(prefix='tvpro-native-evidence-')) / 'native-event-probe.txt')
    if ROOT == logpath or ROOT in logpath.parents:
        parser.error('Log must be outside project directory')
    try:
        with logpath.open('x', encoding='utf-8', newline='\n') as log:
            print(f'Evidence log: {logpath}', flush=True)
            print('Native XAML event probe — not Explorer, not Windhawk runtime qualification', file=log)
            print(f'Windows: {platform.platform()} | machine: {platform.machine()}', file=log)
            for name in SOURCES:
                print(f'{digest(ROOT/name)}  {name}', file=log)
            try:
                env, compiler, include, arch, origin = toolchain(dict(os.environ))
            except (OSError, RuntimeError, UnicodeError, subprocess.TimeoutExpired) as exc:
                print(f'BUILD_NOT_RUN: {exc}', file=log, flush=True)
                print(f'NOT_RUN: {exc}', file=sys.stderr)
                return 2
            env = {key: value for key, value in env.items()
                   if key.upper() not in {'CL', '_CL_', 'LINK', '_LINK_'}}
            print(f'SDK: {include} | compiler: {compiler} | target: {arch}', file=log)
            print(f'Toolchain origin: {origin}', file=log)
            with tempfile.TemporaryDirectory(prefix='tvpro-native-probe-') as temp:
                work = Path(temp)
                exe = work / 'native_event_probe.exe'
                args = [compiler, '/nologo', '/std:c++20', '/EHsc', '/W4', '/utf-8',
                        '/DUNICODE', '/D_UNICODE', f'/I{include}',
                        f'/Fe:{exe}', f'/Fo:{work / "probe.obj"}',
                        ROOT / SOURCES[0], '/link', '/SUBSYSTEM:CONSOLE',
                        '/MANIFEST:EMBED', f'/MANIFESTINPUT:{ROOT / SOURCES[1]}',
                        'windowsapp.lib', 'user32.lib', 'ole32.lib']
                code, _, _ = execute(args, work, 180, log, env)
                if is_control_c_exit(code):
                    print('BUILD_INTERRUPTED: compiler returned STATUS_CONTROL_C_EXIT (0xC000013A); no executable was qualified.', file=log, flush=True)
                    print('INTERRUPTED: native probe compilation was cancelled; rerun the probe in a stable interactive Windows session.', flush=True)
                    return 130
                if code or not exe.is_file():
                    print('BUILD_FAIL', file=log, flush=True)
                    return code or 1
                print(f'BUILD_PASS exe_sha256={digest(exe)}', file=log, flush=True)
                if a.build_only:
                    print('RUN_NOT_RUN', file=log)
                    return 0
                code, stdout, stderr = execute([exe], work, 60, log, env)
                if is_control_c_exit(code):
                    print('RUN_INTERRUPTED: probe process returned STATUS_CONTROL_C_EXIT (0xC000013A); no RUN_PASS.', file=log, flush=True)
                    print('INTERRUPTED: isolated probe execution was cancelled; no qualification result was produced.', flush=True)
                    return 130
                if not code:
                    try:
                        validate_probe_output(stdout, stderr)
                    except ValueError as exc:
                        print(f'RUN_FAIL: {exc}', file=log)
                        return 1
                print('RUN_PASS' if code == 0 else 'RUN_FAIL', file=log)
                print('RUN_PASS' if code == 0 else 'RUN_FAIL', flush=True)
                return code
    except (OSError, RuntimeError) as exc:
        parser.exit(2, f'NOT_RUN/ERROR: {exc}\n')


if __name__ == '__main__':
    sys.exit(main())
