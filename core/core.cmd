@echo off
setlocal
cd /d "%~dp0.."
if not defined JSON_INCLUDE set JSON_INCLUDE=third_party\json\include
if not exist "%JSON_INCLUDE%\nlohmann\json.hpp" exit /b 2
set "flags=/nologo /std:c++20 /MD /EHsc /O2 /Ob2 /Gy /utf-8 /permissive- /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DMIS_INSTALLED /DMIS_PLANET_START /DMIS_LANGUAGE_SOURCE /DMIS_FILM_SOURCE /DMIS_WITH_files /DMIS_WITH_life /DMIS_WITH_media /DMIS_WITH_refs /DMIS_WITH_script"
set "inc=/Icore /Icore\include /Iinclude"
cl %flags% %inc% /I"%JSON_INCLUDE%" /showIncludes /c core\startup.cpp core\services.cpp core\words.cpp core\profile.cpp core\selection.cpp core\life\bind.cpp core\refs\refs.cpp core\files\files.cpp core\script\script.cpp core\media\media.cpp src\engine_adapter.cpp src\dynamic_surface.cpp || exit /b 1
link /nologo /Brepro /DLL /OPT:REF /OUT:mis_core.dll /IMPLIB:mis_core.lib /DEF:core\exports.def startup.obj services.obj words.obj profile.obj selection.obj bind.obj refs.obj files.obj script.obj media.obj engine_adapter.obj dynamic_surface.obj bcrypt.lib user32.lib shell32.lib ole32.lib uuid.lib advapi32.lib d3d11.lib || exit /b 1
dumpbin /exports /imports mis_core.dll > core-symbols.log
