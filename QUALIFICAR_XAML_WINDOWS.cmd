@echo off
setlocal DisableDelayedExpansion
rem Isolated XAML qualification, no Explorer injection or SDK installation.
rem Run from any directory; Python and installed MSVC/SDK are required.
where py.exe >nul 2>&1
if errorlevel 1 goto python
py -3 "%~dp0tools\run_native_event_probe.py" %*
goto finish
:python
where python.exe >nul 2>&1
if errorlevel 1 goto missing
python "%~dp0tools\run_native_event_probe.py" %*
goto finish
:missing
echo NOT_RUN: Python 3 is required. Install Python or run the existing script from your Python environment.
set "rc=2"
goto done
:finish
set "rc=%errorlevel%"
:done
echo.
echo Exit code: %rc%. Send the evidence log indicated above, even if NOT_RUN or FAIL.
pause
exit /b %rc%
