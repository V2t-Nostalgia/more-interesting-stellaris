<!-- SPDX-License-Identifier: MIT -->
# MIS foundation

Private Windows x64 integration branch. These sources build the host, SDK, media libraries and the Hello example. No game installation or private build tooling is required to build. The default host exposes the five baseline functions. Compiling optional groups does not supply a running game, a compatible profile, a trusted provider or permission to use it.

[插件作者手册 · 三个示例与 19 项 SDK 契约](docs/L3.md)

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

## Check the installed Hello plugin from C

After the default install, run these commands from the repository root in
the same x64 developer prompt. Use only a trusted Hello DLL.

~~~bat
cl /nologo /TC /std:c11 /W4 /WX /O2 /DNDEBUG /Iout\install\include core\tests\hello.c /Foout\hello_test.obj /Feout\hello_test.exe
out\hello_test.exe out\install\mis\plugins\hello.dll
~~~

Expect PASS hello_abi and exit code 0. The caller uses the installed
header and loads the C++ DLL by path. No Hello import library, Python,
game or running host is required. With a prebuilt installation you only
need core/tests/hello.c, include/mis/mis.h and mis/plugins/hello.dll in
the layout above, plus the C toolchain and the DLL's runtime dependencies.

The caller supplies five baseline functions. It checks ABI rejection,
both planet declarations, argument copying, object kind and id, missing
and empty messages, diagnostics and replacement. It calls the condition
directly with a country as a negative test. Game dispatch and registration
approval are outside this check. Treat every optional slot independently
and check all required functions before registering anything.

## Write a planet effect and trigger in C

[Orbital Beacon](examples/beacon/README.md) uses only the installed SDK
header and an independent C17 build. Follow the guide to choose two
planets in your own game, mark each in turn in one synchronous event,
and check the script fallback without the DLL. The example is source
only and does not change the default installation.

## Combine two plugins in one story

[The Last Lighthouse · 最后一班引航船](examples/orbitpost/README.md) uses the
existing Hello and Beacon plugins from one ordinary Mod. Follow the
Chinese tutorial to move a light while keeping a message on its original
planet, then compare what players see with either plugin absent. Enable
only this story's Mod for the exercise.

## Share one plugin across independent stories

[Harbor Letters · 港口来信](examples/harbor/README.md) pairs a shared
script fallback with two separately enabled story Mods. Try either or
both, compare the branches without Hello and add your own story.

## Receive illustrated letters from a local program

[Harbor Dispatch · 港湾快讯](examples/mailbox/README.md) pairs an SDK
plugin with a Python responder. Choose a channel and picture in the Mod.
The responder supplies display content. Event options decide whether to
request another letter. Running this example requires the page and
presentation services described in its guide.

## Update text in an open window

[Post text](examples/posttext/README.md) maps two native text controls
to one local reply. The original text stays visible until the reply arrives.
The sample requires a host that supplies the control callbacks in the guide.

## Refresh content before launch

[Register one unpacked Mod](docs/MOD_RESOURCES.md) describes how a host
with resource registration enabled can accept a reviewed change of content
without rebuilding the host or its plugins. Refresh the resource list and
restart the game after editing the Mod.

## Source record

The tracked source snapshot is listed in provenance/source.json. Paths are relative to this directory. Each value is a SHA-256 digest of the original bytes. The README, Git metadata files and provenance files are packaging additions. Verify them separately from the source snapshot. This branch contains no game executable, profile generator, game data, game harness or test DLL. Run build checks separately from in-game acceptance.

## Licensing

See [LICENSE](LICENSE) for the file boundaries and the full texts in
[LICENSES](LICENSES/). Include the applicable notices with distributions.
The ten-file build check does not package license documents.

## Optional event film plugin

From the same developer prompt, use a separate build directory.

~~~bat
cmake -S . -B out/film -G Ninja -DCMAKE_BUILD_TYPE=Release "-DJSON_INCLUDE=%JSON_ROOT%" "-DMIS_GROUPS=life;files;media" -DMIS_EVENT_FILM=ON
cmake --build out/film --parallel 1
cmake --install out/film --prefix out/film-install
~~~

[Cove Dispatch · 海湾来讯](examples/eventfilm/README.md) walks through
importing your own clip, wiring an ordinary event, renaming the picture
and checking the static fallback. The template contains only text.

This adds mis/plugins/eventfilm.dll. The player uses Windows Imaging
Component and WASAPI. The build includes no game binding or content.
Playback requires a verified host with a mounted read-only view, a live
dedicated picture and synchronous withdrawal. Without it the ordinary
event keeps its static picture. Never use a shared sprite as a target.

To author a clip with an audio track, install Python 3.9+, Pillow 10+
and FFmpeg on PATH. Run the following from the source root. Both outputs
are overwritten. The 450 x 150 DDS is the ordinary event picture.

~~~bat
python -B eventfilm/import.py clip.webm mod/mis/event_videos/news.mjf mod/gfx/event_pictures/news.dds 640 240
~~~

Use a dedicated sprite such as GFX_news for that DDS. In a direct child
text file of mod/mis/event_media/ declare the mapping, for example
~~~text
GFX_news = "mis/event_videos/news.mjf"
~~~
For looping use GFX_news = { file = "mis/event_videos/news.mjf" loop = yes }.
Keep movies directly under mis/event_videos/. The authoring tools are
external dependencies and are not needed by the player.

MJF1 stores four ASCII magic bytes followed by little-endian unsigned
32-bit width, height and frame count. Each frame is a little-endian
32-bit byte count followed by that many JPEG bytes. All images precede
the interleaved stereo signed 16-bit little-endian PCM track at 48 kHz
(1600 sample pairs per frame at 30 fps). Limit each dimension to 2-2048,
the canvas to 2097152 pixels, the duration to 900 frames and the entire
file to 16 MiB. The mounted snapshot has a combined limit of 64 MiB.
