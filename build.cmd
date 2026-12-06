@echo off
rem CompanionVATS.dll, the xNVSE plugin of the Companion VATS mod. Copyright (C) 2026 Komacheee
rem SPDX-License-Identifier: GPL-3.0-or-later
rem
rem 32-bit Release build with Visual Studio's MSVC and the CMake and Ninja that ship with it.
rem   build.cmd                      builds build\CompanionVATS.dll
rem   build.cmd "<folder>"           also copies it there (e.g. a mod's nvse\plugins); close the game first
rem Visual Studio is found with vswhere; set VS=<install folder> to pick one yourself.
setlocal
if not defined VS for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio with the C++ tools not found: set VS=^<install folder^> & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" x86 >nul || exit /b 1
set "PATH=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
cd /d "%~dp0"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build || exit /b 1
echo built: build\CompanionVATS.dll
if "%~1"=="" exit /b 0
if not exist "%~1" mkdir "%~1"
copy /y "build\CompanionVATS.dll" "%~1\CompanionVATS.dll" >nul || exit /b 1
echo copied to: %~1\CompanionVATS.dll
