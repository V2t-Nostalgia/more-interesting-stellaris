<!-- SPDX-License-Identifier: MIT -->
# Source layout

The player package is built from the source tree. Use the [Windows build](BUILD-WINDOWS.md) followed by [package assembly](PACKAGE.md). Each package combines files under [distribution](../distribution/) with inputs named in [files.json](../distribution/files.json). The installer and the game do not read this build-time file.

| Area | Source | Role |
| --- | --- | --- |
| Installation | [Installer](../tools/Install.cs) · [Windows UI](../tools/Setup.cs) · [Steam discovery](../tools/Steam.cs) | Copy or upgrade components, track ownership and restore earlier files on removal. |
| Startup | [Loader](../platform/windows/loader/) · [Mod selection](../core/selection.cpp) · [Host](../core/startup.cpp) | Read the enabled playset, resolve the requested capabilities and initialize the providers. |
| Script API | [Header](../core/include/mis/mis.h) · [Registration](../core/words.cpp) · [SDK guide](L3.md) | Connect script effects, triggers and text functions to plugin callbacks. |
| Game integration | [Provider](../platform/windows/provider/) · [Runtime](../platform/windows/runtime/) | Expose game services using the included Windows build data. |
| Flight | [Helm](../platform/windows/helm/) · [Mod](../distribution/parts/02-Helm/) | Translate pilot inputs into orders and track the selected ship. |
| Camera | [Cinematography](../plugins/cinematography/) · [Storyboard export](../author/movie/build.py) | Bind shot subjects in the current game and play the sequence. |
| Video and music | [Film](../eventfilm/) · [Music](../plugins/music/) | Present event media and control the game playlist. |
| Text and news | [Text plugin](../examples/posttext/) · [Country events](../distribution/parts/03-GalaxyInternet/documents/mod/galaxyinternet/events/gi_news.txt) · [Local service](../platform/windows/station/) · [Backend](../demos/galaxyinternet/playset/backend.py) | Route facts from the appropriate country to a local process and update text in an open window. |

## Development examples

Use [the example inventory](../examples/README.md) to check prerequisites. The [Lua examples](../plugins/lua/README.md) and [MIS Line](MIS_LINE.md) are separate projects. The standalone launcher under `tools/launcher/`, the early camera demo under `demos/movie/` and the multi-site authoring exercises under `demos/galaxyinternet/` document earlier workflows. Follow the [current installation instructions](../README.md#installation) for the player package.

## Packaging boundaries

Keep scripts and assets with the mod. A mod requests an installed capability by name. Installing a new native plugin also requires a provider entry and its binary. The host does not need to be rebuilt when a mod reuses installed capabilities.

The supported game build is identified in the root README. This tree contains the runtime information for that build. Cross-version discovery tools and game files are not part of the build. A port to another game build needs a separate compatibility review.
