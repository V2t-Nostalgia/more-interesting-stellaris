@echo off
rem SPDX-License-Identifier: MIT
setlocal EnableExtensions DisableDelayedExpansion
if /i "%~nx0"=="build.cmd" goto compile
cd /d "%~dp0.." || exit /b 1
if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ready
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
set "VSROOT="
for /f "usebackq delims=" %%V in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT goto missing
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
:ready
python -B tools\build-windows.py
exit /b %errorlevel%

:missing
echo Run from an x64 Native Tools Command Prompt for Visual Studio. 1>&2
exit /b 1

:compile
rem The Python driver calls this copy in a fresh directory under out.
set CL=/experimental:deterministic /pathmap:"%CD%=."
set "JSON_INCLUDE=%CD%\nat\vendor"
python -B loader\exports.py || exit /b 1
ml64 /nologo /c forward.asm || exit /b 1
cl /nologo /LD /std:c++17 /O2 /MT /EHsc loader\entry.cpp forward.obj /link /DEF:forward.def /Brepro /OUT:d3d9.dll || exit /b 1
python -B loader\check_exports.py d3d9.dll || exit /b 1
call pub\core\core.cmd > ..\core.log 2>&1 || (echo See out\core.log 1>&2 & exit /b 1)
cd /d "%~dp0" || exit /b 1
call :platform > ..\platform.log 2>&1 || (echo See out\platform.log 1>&2 & exit /b 1)
cd /d "%~dp0" || exit /b 1
cl /nologo /std:c++20 /utf-8 /MD /EHsc /W4 /WX /O2 /LD /Ipub\core\include /I"%JSON_INCLUDE%" pub\examples\posttext\posttext.cpp bcrypt.lib /link /Brepro /OUT:posttext.dll || exit /b 1
cl /nologo /std:c++20 /MD /EHsc /O2 /utf-8 /Ipub\core\include /LD pub\plugins\music\plugin.cpp nat\mis_native.lib /link /Brepro /OUT:music.dll || exit /b 1
cd nat || exit /b 1
cl /nologo /std:c++20 /MD /EHsc /O2 /utf-8 /DNDEBUG /DMIS_JOINT_HELM /DMIS_CAMERA_SPATIAL_BORROW /DMIS_SPATIAL_API=__declspec(dllimport) /I..\pub /I..\pub\core\include /LD ..\pub\plugins\cinematography\plugin.cpp ..\pub\plugins\cinematography\spatial_provider.cpp ..\movie_view.cpp mis_native.lib /link /Brepro /OUT:camera.dll || exit /b 1
cd ..\film || exit /b 1
cl /nologo /std:c++20 /O2 /MD /EHsc /utf-8 /DNDEBUG /I..\pub\core\include /I..\pub\include /I..\pub\eventfilm /LD ..\pub\eventfilm\plugin.cpp ..\pub\eventfilm\player.cpp ..\pub\src\event_media.cpp /link /Brepro /OUT:eventfilm.dll || exit /b 1
cd .. || exit /b 1
cl /nologo /std:c++20 /O2 /MT /EHsc /LD /Ipub\core\include pub\demos\galaxyinternet\news\country.cpp /link /Brepro /out:gi_country.dll || exit /b 1
cd nat\station || exit /b 1
cl /nologo /std:c++20 /O2 /MT /EHsc /LD adapter.cpp /link /Brepro /out:local.dll || exit /b 1
cd ..\.. || exit /b 1
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /target:winexe /optimize+ /out:MIS-Setup.exe /reference:System.Windows.Forms.dll /reference:System.Drawing.dll pub\tools\Install.cs pub\tools\Setup.cs pub\tools\Steam.cs || exit /b 1
exit /b 0

:platform
setlocal
cd nat || exit /b 1
lib /nologo /def:base\core\exports.def /machine:x64 /name:mis_core.dll /out:base\mis_core.lib || exit /b 1
set "G=rt"
set "flags=/nologo /std:c++20 /MD /EHsc /O2 /Ob2 /Gy /showIncludes /utf-8 /permissive- /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DMIS_PLANET_START /DMIS_LANGUAGE_SOURCE /DMIS_FILM_SOURCE /DMIS_WITH_files /DMIS_WITH_life /DMIS_WITH_media /DMIS_WITH_refs /DMIS_WITH_script"
set "inc=/Ibase /Ibase\core /Ibase\core\include /Ibase\include /Ivendor /I%G%\include /I%G% /Iprivate"
cl %flags% %inc% /c private\provider.cpp private\delivery.cpp read_view.cpp %G%\memory_reader.cpp %G%\versions\stellaris_4_6_2_windows.cpp || exit /b 1
link /nologo /Brepro /DLL /OPT:REF /OUT:mis_native.dll /IMPLIB:mis_native.lib provider.obj delivery.obj read_view.obj memory_reader.obj stellaris_4_6_2_windows.obj base\mis_core.lib bcrypt.lib user32.lib shell32.lib ole32.lib uuid.lib advapi32.lib d3d11.lib || exit /b 1
cl %flags% %inc% /LD base\plugins\camera\helm.cpp read_view.cpp memory_reader.obj stellaris_4_6_2_windows.obj mis_native.lib user32.lib gdi32.lib /link /Brepro /OPT:REF /OUT:mis_helm.dll || exit /b 1
exit /b 0
