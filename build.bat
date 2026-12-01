@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist "%~dp0..\unirtos-quecthing\CMakeLists.txt" goto build
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\prepare.ps1"
if errorlevel 1 goto done
unirtos-cli env-setup
if errorlevel 1 goto done
:build
unirtos-cli build
:done
set "build_result=%errorlevel%"
popd
exit /b %build_result%
