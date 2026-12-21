from pathlib import Path
from types import SimpleNamespace
import io
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import run_native_event_probe as r


class WindowsProbeRunner(unittest.TestCase):
    def test_control_c_status_is_classified_as_interruption_not_build_failure(self):
        # Windows may expose this NTSTATUS as unsigned or signed 32-bit.
        self.assertTrue(r.is_control_c_exit(3221225786))
        self.assertTrue(r.is_control_c_exit(-1073741510))
        self.assertFalse(r.is_control_c_exit(1))
        self.assertFalse(r.is_control_c_exit(0))
        self.assertFalse(r.is_control_c_exit(None))

    def test_pass_requires_ten_unique_ordered_cases_and_final_marker(self):
        good = [f'PASS N{i:02} case' for i in range(1, 11)] + [r.FINAL_MARKER]
        good.insert(4, r.FENCE_MARKER)
        r.validate_probe_output('\n'.join(good), '')
        for bad in (good[1:], good[:2]+good[1:], good[:-1], good[:4]+good[5:],
                    [good[1], good[0], *good[2:]], [*good, 'late output'],
                    [*good[:-1], 'FAIL teardown', good[-1]]):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                r.validate_probe_output('\n'.join(bad), '')
        with self.assertRaises(ValueError):
            r.validate_probe_output('\n'.join(good), 'FAIL native exception')

    def test_native_arch_and_environment_normalization(self):
        self.assertEqual(r.native_arch({'PROCESSOR_ARCHITECTURE':'AMD64'}), 'x64')
        self.assertEqual(r.native_arch({'PROCESSOR_ARCHITECTURE':'x86',
                                        'PROCESSOR_ARCHITEW6432':'ARM64'}), 'arm64')
        with self.assertRaises(RuntimeError):
            r.native_arch({'PROCESSOR_ARCHITECTURE':'x86'})
        self.assertEqual(r.parse_environment('=C:=C:\\dir\r\nPath=C:\\a b\r\nWindowsSdkDir=C:\\SDK\r\nX=a=b\r\n'),
                         {'PATH':'C:\\a b','WINDOWSSDKDIR':'C:\\SDK','X':'a=b'})

    def test_existing_developer_environment(self):
        with tempfile.TemporaryDirectory(prefix='qualificação com espaço ') as d:
            root = Path(d)
            inc = root/'Include'/'10.0.0.0'/'cppwinrt'/'winrt'
            inc.mkdir(parents=True)
            (inc/'Windows.UI.Xaml.h').touch()
            env = {'processor_architecture':'AMD64','VSCMD_ARG_TGT_ARCH':'x64',
                   'Path':'native tool path','WindowsSdkDir':str(root),'WindowsSDKVersion':'10.0.0.0\\'}
            with patch.object(r.shutil, 'which', return_value='native-cl.exe') as which:
                e, compiler, sdk, arch, origin = r.toolchain(env)
            self.assertEqual((compiler,sdk,arch), ('native-cl.exe',inc.parent,'x64'))
            self.assertEqual(e['PATH'], 'native tool path')
            self.assertIn('existing', origin)
            which.assert_called_once_with('cl.exe', path='native tool path')

    def test_discovery_uses_installed_toolchain_with_unicode_paths(self):
        with tempfile.TemporaryDirectory(prefix='qualificação com espaço ') as d:
            root = Path(d)
            installer = root/'Microsoft Visual Studio'/'Installer'
            installer.mkdir(parents=True)
            vswhere = installer/'vswhere.exe'; vswhere.touch()
            install = root/'Visual Studio 2026'/'Edição'
            devcmd = install/'Common7'/'Tools'/'VsDevCmd.bat'
            devcmd.parent.mkdir(parents=True); devcmd.touch()
            inc = root/'SDK'/'Include'/'10.0.0.0'/'cppwinrt'/'winrt'
            inc.mkdir(parents=True); (inc/'Windows.UI.Xaml.h').touch()
            output = '\r\n'.join(['VSCMD_ARG_TGT_ARCH=x64','Path=novo caminho',
                  f'WindowsSdkDir={root / "SDK"}','WindowsSDKVersion=10.0.0.0'])
            replies = [SimpleNamespace(returncode=0, stdout=(str(install)+'\n').encode('utf-8')),
                       SimpleNamespace(returncode=0, stdout=output.encode('utf-16-le'))]
            env = {'PROCESSOR_ARCHITECTURE':'AMD64','ProgramFiles(x86)':str(root),
                   'PATH':'original','SystemRoot':str(root)}
            with patch.object(r.subprocess,'run',side_effect=replies) as run, \
                 patch.object(r.shutil,'which',return_value='native-cl.exe'):
                selected, compiler, sdk, arch, origin = r.toolchain(env)
            self.assertEqual((compiler,sdk,arch,origin), ('native-cl.exe',inc.parent,'x64',str(devcmd)))
            self.assertEqual(selected['PATH'], 'novo caminho')
            self.assertEqual(run.call_args_list[0].args[0][0],str(vswhere))
            self.assertEqual(run.call_args_list[1].kwargs['env']['TVPRO_VSDEVCMD'],str(devcmd))
            self.assertIn('call "%TVPRO_VSDEVCMD%"',run.call_args_list[1].args[0])

    def test_missing_toolchain_is_not_run(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaisesRegex(RuntimeError,'vswhere not found'):
                r.toolchain({'PROCESSOR_ARCHITECTURE':'AMD64','ProgramFiles(x86)':d})

    def test_process_failures_preserve_diagnostics(self):
        for exc, code in ((FileNotFoundError('missing compiler'),126),
                          (subprocess.TimeoutExpired('probe',1,output=b'partial'),124)):
            log = io.StringIO()
            with patch.object(r.subprocess,'run',side_effect=exc):
                actual, _, _ = r.execute(['probe'], ROOT, 1, log, {})
            self.assertEqual(actual, code)
            self.assertIn('FAIL',log.getvalue())

    def test_detach_attempts_both_sources_before_checking_result(self):
        code = (ROOT/'experimental/native_event_probe.cpp').read_text()
        self.assertIn('const auto label = self->labelEvents->Detach();',code)
        self.assertIn('const auto editor = self->editorEvents->Detach();',code)
        self.assertIn('if (label != Result::Complete || editor != Result::Complete)',code)


    def test_probe_avoids_win32_getcurrenttime_macro_collision(self):
        code = (ROOT/'experimental/NativeElementEvents.hpp').read_text()
        self.assertLess(code.index('#include <windows.h>'), code.index('#undef GetCurrentTime'))
        self.assertLess(code.index('#undef GetCurrentTime'), code.index('#include <winrt/Windows.UI.Xaml.h>'))

    def test_probe_requires_deferred_text_work_for_each_source(self):
        code = (ROOT/'experimental/native_event_probe.cpp').read_text()
        self.assertIn('host->textPasses[0] > beforeTextPasses[0]', code)
        self.assertIn('host->textPasses[1] > beforeTextPasses[1]', code)
        self.assertIn('update(0, reasons)', code)
        self.assertIn('update(1, reasons)', code)
        self.assertIn('le.LiveDelegates() == 4 && ee.LiveDelegates() == 4', code.split('PASS N03', 1)[1])

    def test_probe_detach_observations_are_not_delayed_until_after_pump(self):
        code = (ROOT/'experimental/native_event_probe.cpp').read_text()
        detach = code.split('case kDetach:', 1)[1].split('case WM_CLOSE:', 1)[0]
        self.assertLess(detach.index('labelControl.Text('), detach.index('HasPostedWork()'))
        self.assertLess(detach.index('HasPostedWork()'), detach.index('labelEvents->Detach()'))
        self.assertLess(detach.index('editorEvents->Detach()'), detach.index('labelAtDetach = Snapshot'))
        self.assertIn('Check(host->pendingAtDetach,', code)
        self.assertIn('auto lCounts = host->labelAtDetach, eCounts = host->editorAtDetach;', code)
        self.assertIn('beforeWork = host->workAtDetach;', code)
        self.assertIn('Snapshot(le) == lCounts', code)
        self.assertIn('if (msg.message == WM_QUIT) Fail(', code)


if __name__ == '__main__':
    unittest.main()
