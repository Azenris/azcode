@echo off
setlocal

pushd "%~dp0"
bash clean.sh
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%