@echo off
setlocal
cd /d "%~dp0.."
if exist env.bat call env.bat
set "EXE=build\release\DeployDemo.exe"
set "OUT=dist\windows"
if not exist "%EXE%" exit /b 1
if exist "%OUT%" (
    if exist "dist\windows.previous" (
        echo Move dist\windows.previous before deploying again.
        exit /b 1
    )
    ren "%OUT%" windows.previous || exit /b 1
)
mkdir "%OUT%" || exit /b 1
copy /y "%EXE%" "%OUT%\" >nul || exit /b 1
windeployqt --release --compiler-runtime --no-translations --no-opengl-sw --dir "%OUT%" "%OUT%\DeployDemo.exe" || exit /b 1
> "%OUT%\qt.conf" echo [Paths]
>> "%OUT%\qt.conf" echo Plugins=.
echo Ready: %OUT%\DeployDemo.exe
