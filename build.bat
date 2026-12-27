@echo off
setlocal

pushd "%~dp0"
bash build.sh %*
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%