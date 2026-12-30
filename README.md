<!-- SPDX-FileCopyrightText: 2026 more-interesting-stellaris contributors -->
<!-- SPDX-License-Identifier: MIT -->

# More Interesting Stellaris

**English** · [简体中文](README.zh-CN.md)

**More Interesting Stellaris (MIS) is a modding framework for Stellaris that extends PDXScript through native plugins.** Plugins register effects and triggers that mods can use alongside built-in script commands.

A mod declares its dependencies in `mis/requires.txt`. At startup, MIS reads those declarations from the active playset and loads the corresponding installed plugins. Multiple mods can share the same plugin. Authors can change scripts and assets without rebuilding MIS.

**Supported game build** · Windows x64 · Stellaris 4.6.2 (Steam build 27144646)

**Development status: Alpha**

MIS is under active development. Even tested features may behave unexpectedly with different mod combinations, save files, or multiplayer setups. See [Diagnostics and contributions](#diagnostics-and-contributions) for bug reports.

> [!WARNING]
> MIS is an unofficial project and is not affiliated with or endorsed by Paradox Interactive.
> MIS loads its native runtime and plugins into the Stellaris process. Install plugins only from trusted sources and back up your saves before use.

[Capabilities](#capabilities) · [Installation](#installation) · [Example mods](#example-mods) · [Scripting](#scripting) · [Plugin development](#plugin-development) · [Building from source](#building-from-source) · [Compatibility](#compatibility)

## Capabilities

| Capability | Package | Function |
| --- | --- | --- |
| `eventfilm` | `01-MIS` | Play video with audio in [event windows](examples/eventfilm/README.md). The [dialogue tools](dialogue/README.md) also support per-option clips with a separate routing provider. |
| `posttext` | `01-MIS` | Update [text in an open window](examples/posttext/README.md) with replies from a local program. |
| `music` | `01-MIS` | Select a track from the in-game playlist by name or stop playback. |
| `camera` | `01-MIS` | [Script camera shots](plugins/cinematography/README.md) using visible planets, stars, ships and fleets as reference points or targets. |
| `helm` | `02-Helm` | Handle ship selection, flight controls, hyperlane travel and return to map controls for Helm. |
| `local-news` | `03-GalaxyInternet` | Process [country events](distribution/parts/03-GalaxyInternet/documents/mod/galaxyinternet/events/gi_news.txt) locally and deliver reports through `posttext`. |

## Installation

Download [Player.zip](https://github.com/V2t-Nostalgia/more-interesting-stellaris/releases/download/v0.1.0-alpha.1/Player.zip) from [Releases](https://github.com/V2t-Nostalgia/more-interesting-stellaris/releases). GitHub’s automatic source archives contain no installer. To build a local package, follow [Building from source](#building-from-source).

1. Close Stellaris and the Paradox Launcher. Extract `Player.zip` and run `MIS-Setup.exe`.
2. Verify the game directory. If the game uses `-userdir`, enter the same absolute path in the installer.
3. Select **安装或升级…** (Install or upgrade), choose `01-MIS`, then repeat for each optional package.
4. Start Stellaris from Steam. Add the installed mods to a playset in the Paradox Launcher and enable them.

The player package requires no compiler or separate Python installation. If the Visual C++ runtime is missing, run the x64 installer in `Prerequisites`.

Close Stellaris and the launcher before upgrading or uninstalling. Use the same game and user directories. To uninstall one project, select **卸载作品…** and choose its extracted directory. **卸载全部** removes the packages listed in `MIS.install` and preserves files detected as modified. Keep the manifest and any renamed copy of a pre-existing `d3d9.dll` so the installer can restore it.

## Example mods

The three projects provide four optional mods. Enable them separately or together. Helm does not migrate flight state from earlier versions. Use a new game to test flight controls and opening sequences.

| Project | Package | Activation |
| --- | --- | --- |
| Helm | `02-Helm` | After any opening camera sequence, select an idle single-ship fleet you own. Unpause and press **F8** to take control. Use **W** to advance or resume and **A/D** to steer. Release **W** and press **S** to slow down. Press **F8** again to return to the map. |
| GalaxyInternet | `03-GalaxyInternet` | Open the planetary decisions on your capital and select **Open Galaxy Internet**. Change the first contact policy and reopen the news page to view the domestic report. |
| Movie Stellaris | `05-Transit` | Enter the capital system before unpausing a new game. The camera focuses on the star on day three. |
| Movie Stellaris | `04-Crossing` | In a new game, stay in the capital system view and give one of your single-ship fleets a long in-system move order. On day seven the fleet must still be moving in the capital system for the sequence to run. |

Transit and Crossing are one-time opening events. Neither includes a replay control.

## Scripting

### Camera example

Add the following line to `mis/requires.txt` in the mod root.

```text
camera
```

Place this block in an option of a player country event. The player must be viewing the home system when the option runs.

```pdxscript
home_planet = {
    mis_camera_anchor = yes
    solar_system = { star = { mis_camera_target = yes } }
    mis_camera_shot = {
        anchor = saved
        target = saved
        distance = 220
        yaw = 1
        pitch = 0.45
        seconds = 3
    }
}
```

`mis_camera_anchor` sets the homeworld as the reference point. `mis_camera_target` selects the system’s star. `mis_camera_shot` uses these saved references for a three-second shot. The event resolves both objects from the current country at runtime.

The two [example projects](docs/AUTHOR-GUIDE.md#从工程导出两套分镜) can be exported with Python alone. The [Movie Stellaris authoring tools](tools/cinematography/README.md) support local preview through the Model Context Protocol (MCP) and export to PDXScript. Playback of exported sequences requires the camera plugin. Players do not need an MCP client.

### Combining plugins

List one capability per line in [the mod declaration](docs/MOD_RESOURCES.md). For example, an event using video and music declares both `eventfilm` and `music`. To select a track, use its playlist name in an effect such as `mis_play_song = "maintheme"`. Use `mis_stop_music = yes` to stop playback.

Keep event conditions, choices and gameplay consequences in the event script so that playback can fail without blocking a choice. See [The Last Lighthouse](examples/orbitpost/README.md) for a mod that uses two plugins and [Harbor Dispatch](examples/mailbox/README.md) for communication with a local process.

## Plugin development

See the [author guide](docs/AUTHOR-GUIDE.md) and [example inventory](examples/README.md) for dependencies. Hello, Beacon and the mailbox example require separate builds and installation. They are not included in `01-MIS`.

A native plugin uses the [C API](core/include/mis/mis.h) to register script names, parameter types, valid scopes and callbacks. The host dispatches calls to the registered implementation. The game adapter supplies access to the supported Stellaris build.

- [SDK build and offline tests](docs/L3.md#build)
- [Hello plugin](examples/hello/hello.cpp) and [its calling event](examples/hello/mod/events/hello.txt)

## Building from source

[Source layout and component map](docs/SOURCE.md)

This repository includes the MIS source for the entire player package, including the [Windows adapter and flight controls](platform/windows/), [host](core/), [plugins](plugins/), installer and [mod files](distribution/). The build uses the included Stellaris 4.6.2 data. It requires neither a game installation nor the tools used to produce that data.

1. Set up the toolchain in the [Windows build guide](docs/BUILD-WINDOWS.md) and run `tools\build-windows.cmd`. The binaries go to `out/bin/`.
2. Prepare embedded Python and the Visual C++ Redistributable as described in [Packaging](docs/PACKAGE.md). Run `python -B tools/package_release.py`.
3. Find `Player.zip` and its checksums in `out/release/`. Run `python -B tools/package_release.py --check` to verify the package.

Plugin developers can use the SDK’s separate CMake build without assembling a player package.

## Compatibility

- **Mod layout** — Use unpacked mods with a `path` descriptor. MIS skips archive-only descriptors.
- **Plugin installation** — Each new native plugin needs an entry in the installation’s `mis/plugins.json`. Mods that use an installed capability only declare its name.
- **Multiplayer** — Use the same game build, MIS package, playset and load order on all machines. Multiplayer verification is in progress.
- **Cameras** — Shots use objects visible to the local player in the current system. Camera commands do not change systems or reveal hidden objects.

## Diagnostics and contributions

Check `mis.log` in the game directory for loading errors and `logs/error.log` in the Stellaris user directory for script errors. Issue reports should include the Stellaris version and MIS release tag or commit, active mods, minimal reproduction steps, expected behavior and observed behavior. For multiplayer issues, identify which player performed each action and what each player observed.

## License

MIS uses MPL-2.0 and MIT on a per-file basis. See [LICENSE](LICENSE) for file coverage and [LICENSES](LICENSES/) for the full terms.
