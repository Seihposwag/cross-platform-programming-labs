@echo off
rem Set the Qt root, version and MinGW kit installed on your PC.
set "QT_ROOT=C:\Qt"
set "CMAKE_PREFIX_PATH=%QT_ROOT%\6.12.1\mingw_64"
set "PATH=%CMAKE_PREFIX_PATH%\bin;%QT_ROOT%\Tools\mingw1510_64\bin;%QT_ROOT%\Tools\CMake_64\bin;%QT_ROOT%\Tools\Ninja;%PATH%"
