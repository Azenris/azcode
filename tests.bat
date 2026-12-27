@echo off
setlocal

call "%~dp0build.bat" debug
if errorlevel 1 exit /b %errorlevel%

ctest --preset debug
exit /b %errorlevel%