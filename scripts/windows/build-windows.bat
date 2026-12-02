@echo off
rem Builds ksnip for Windows. Needs: Visual Studio Build Tools (C++), Qt 5.15.2 msvc2019_64, CMake + Ninja (both come with the Build Tools).
rem Usage:  scripts\windows\build-windows.bat [version-suffix]      example: build-windows.bat modern16
rem Set QT_DIR first if Qt is not in C:\Qt\5.15.2\msvc2019_64
setlocal
if "%QT_DIR%"=="" set "QT_DIR=C:\Qt\5.15.2\msvc2019_64"
set "SUFFIX=%~1"
if "%SUFFIX%"=="" set "SUFFIX=modern"

set "ROOT=%~dp0..\.."
for %%i in ("%ROOT%") do set "ROOT=%%~fi"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
if "%VSDIR%"=="" (echo Visual Studio Build Tools not found & exit /b 1)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
set "PATH=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"

cd /d "%ROOT%"
git submodule update --init --recursive
if not exist build mkdir build
cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=%QT_DIR% -DBUILD_TESTS=OFF -DVERSION_SUFIX=%SUFFIX% "-DCMAKE_CXX_FLAGS=/FI%ROOT%\scripts\windows\msvc_qt_shim.h /EHsc" -DUSE_SUBMODULE_KIMAGEANNOTATOR=ON -DUSE_SUBMODULE_KCOLORPICKER=ON .. || exit /b 1
cmake --build . || exit /b 1
echo.
echo Built: %ROOT%\build\src\ksnip.exe
