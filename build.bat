@echo off
setlocal
pushd "%~dp0" || exit /b 1
unirtos-cli env-setup
if errorlevel 1 goto done
unirtos-cli build
:done
set "build_result=%errorlevel%"
popd
exit /b %build_result%
