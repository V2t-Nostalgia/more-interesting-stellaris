<!-- SPDX-License-Identifier: MIT -->
# MIS foundation

Private Windows x64 integration branch. These sources build the host, SDK, media libraries and the Hello example. No game installation or private build tooling is required to build. The default host exposes the five baseline functions. Compiling optional groups does not supply a running game, a compatible profile, a trusted provider or permission to use it.

## Clean build

Install the Visual Studio 2022 C++ x64 tools, a Windows SDK, CMake 3.20 or newer, Ninja and the headers from nlohmann/json v3.12.0. Use that release's complete include directory, with nlohmann/json.hpp immediately underneath it. No JSON library needs to be linked. Open an x64 Native Tools command prompt with CMake and Ninja on PATH. From the root of a fresh checkout, set JSON_ROOT to the absolute include directory and run the following commands.

~~~bat
set "JSON_ROOT=C:\deps\json-3.12.0\include"
cmake -S . -B out/default -G Ninja -DCMAKE_BUILD_TYPE=Release "-DJSON_INCLUDE=%JSON_ROOT%"
cmake --build out/default --parallel 1
cmake --install out/default --prefix out/install
~~~

Expect ten installed files including bin/mis_core.dll, mis/plugins/hello.dll, include/mis/mis.h and the Hello mod. The host DLL must export only mis_start. Inspect it with dumpbin /exports out\install\bin\mis_core.dll.

To check linkage of the six existing groups, use a separate build directory.

~~~bat
cmake -S . -B out/groups -G Ninja -DCMAKE_BUILD_TYPE=Release "-DJSON_INCLUDE=%JSON_ROOT%" "-DMIS_GROUPS=life;files;refs;script;text;media"
cmake --build out/groups --parallel 1
cmake --install out/groups --prefix out/groups-install
~~~

## Source record

The tracked source snapshot is listed in provenance/source.json. Paths are relative to this directory. Each value is a SHA-256 digest of the original bytes. The README, Git metadata files and provenance files are packaging additions. Verify them separately from the source snapshot. This branch contains no game executable, profile generator, game data, harness or test DLL. Run build checks separately from in-game acceptance.

## Licensing

See [LICENSE](LICENSE) for the file boundaries and the full texts in
[LICENSES](LICENSES/). Include the applicable notices with distributions.
The ten-file build check does not package license documents.
