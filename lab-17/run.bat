@echo off
setlocal
cd /d "%~dp0"
call env.bat || exit /b 1
start "" build\release\PlatformDemo.exe
