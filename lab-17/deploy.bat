@echo off
setlocal
cd /d "%~dp0"
call env.bat || exit /b 1
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build/release --parallel 4 || exit /b 1
if not exist dist\windows mkdir dist\windows
copy /Y build\release\PlatformDemo.exe dist\windows\ || exit /b 1
windeployqt --release --compiler-runtime --no-translations --no-opengl-sw --dir dist\windows dist\windows\PlatformDemo.exe || exit /b 1
if "%~1"=="" pause
