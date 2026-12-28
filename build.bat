@echo off
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=debug"

if /I "%CONFIG%"=="debug" set "CONFIG=debug"
if /I "%CONFIG%"=="release" set "CONFIG=release"

if not "%CONFIG%"=="debug" if not "%CONFIG%"=="release" (
    echo Usage: %~nx0 [debug^|release] 1>&2
    exit /b 2
)

pushd "%~dp0"

cmake --preset %CONFIG%
if errorlevel 1 goto fail

cmake --build --preset %CONFIG% --parallel
if errorlevel 1 goto fail

popd
exit /b 0

:fail
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
