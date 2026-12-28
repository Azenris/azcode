@echo off
setlocal

set "CONFIG=debug"
if /I "%~1"=="release" (
	set "CONFIG=release"
	shift
) else if /I "%~1"=="debug" (
	shift
)
if "%~1"=="" set "SCRIPT=example\files.azc"
if not "%~1"=="" set "SCRIPT=%~1"

call "%~dp0build.bat" %CONFIG%
if errorlevel 1 exit /b %errorlevel%

pushd "%~dp0"
"%~dp0build\Windows\%CONFIG%\bin\azcode.exe" "%SCRIPT%" %2 %3 %4 %5 %6 %7 %8 %9
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%