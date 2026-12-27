@rem SPDX-License-Identifier: MPL-2.0
@echo off
setlocal
cd /d "%~dp0"
if not exist tmp mkdir tmp
set "TEMP=%CD%\tmp"
set "TMP=%TEMP%"
if "%JSON_INCLUDE%"=="" set "JSON_INCLUDE=%CD%\vendor"
if "%VCVARS%"=="" set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
call "%VCVARS%" || exit /b 1
cl /nologo /std:c++20 /EHsc /O2 /MT /utf-8 /W4 /D_WIN32_WINNT=0x0A00 /I"%JSON_INCLUDE%" launch.cpp bcrypt.lib user32.lib comdlg32.lib advapi32.lib /link /SUBSYSTEM:WINDOWS /OUT:launcher.exe
