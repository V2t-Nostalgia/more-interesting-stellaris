<!-- SPDX-License-Identifier: MIT -->
# Runtime declarations for Stellaris 4.6.2

## Mod authors

Enable the unpacked Mod in the official playset. The [selector](../core/selection.cpp) reads `enabled_mods` from the active user directory’s `dlc_load.json`. Each external `.mod` descriptor needs a quoted `path` pointing to the Mod root, for example `path="mod/cove"`. A relative path starts in the user directory. Update it after renaming a folder. Archive-only descriptors are skipped.

Put `mis/requires.txt` beside your content, under the same root as `descriptor.mod`. Use UTF-8, one exact capability per line. Blank lines and everything from `#` to the end of a line are ignored. Merge requests when adding a feature to an existing Mod. Each Mod using a feature should request it itself, even when another Mod uses the same plugin. A request selects a provider from the installed index. It cannot install a DLL, launch a program by path or supply a service.

| R30 capability | Installed provider | When to use it |
|---|---|---|
| `eventfilm` | 01-MIS / eventfilm.dll | [Event picture and movie](../examples/eventfilm/README.md) ([dialogue routing](../dialogue/README.md) needs extra host support) |
| `posttext` | 01-MIS / posttext.dll | [Text controls](../examples/posttext/README.md) with a separate content provider |
| `camera` | 01-MIS / camera.dll | [Scripted shots](../plugins/cinematography/README.md) |
| `music` | 01-MIS / music.dll | Music effects such as `mis_play_song` |
| `helm` | 02-Helm / mis_helm.dll | Internal to the shipped driving Mod |
| `local-news` | 03-GalaxyInternet / gi_country.dll | GalaxyInternet also requests `posttext` in the same Mod |

For example, a movie with a dynamic text panel requests both features.

~~~text
eventfilm
posttext
~~~

Keep the actual resources in the requesting Mod. The implementation checks the mounted origin and owns the file formats and any optional service. Restart after edits. Content changes do not require a new provider index or a host rebuild. Check `mis.log` beside the game executable. Look for `loaded capability` and then `committed`. A missing provider produces `resolve request: no available provider for`. A rejected batch can produce `disabled capability`. Check the preceding filename and reason. Other providers can still load. Always keep a usable static or scripted fallback.

## Plugin authors

The trusted installation supplies `mis/plugins.json`. The R30 index identifies the platform by `file` and `sha` and each provider by `capability`, `plugin` and `dll`, with `words` for script publishers. The digest fields hold SHA-256 values. The selector reports a digest mismatch and continues. A missing required file or unreadable declaration can prevent that provider from loading. Only use trusted builds.

Each script publisher installs its [word declaration](../core/word_file.h) next to the DLL, appending `.words` to its full name. Use one row per word with a kind, a name, space-separated scopes, a vertical bar and the exact parameter declaration. Keep the bar for empty parameters. For example, [Beacon](../examples/beacon/beacon.dll.words) declares

~~~text
effect orbit_set_beacon planet|
trigger orbit_has_beacon planet|
~~~

Use `effect` or `trigger` for simulation and `text` for a parameterless text callback. Basic scopes are `planet` and `country`. With the matching providers, `fleet` supports actions and conditions and `ship` supports actions. Local `world_effect` and `page_effect` declarations require a world subscription and only accept planet or country scopes. Page actions also require page authorization. The [registration batch](../core/admit.inc) must match the declaration. A plugin with no words, such as eventfilm, may omit the word file and digest.

See the [SDK guide](L3.md) for offline tests and the [example inventory](../examples/README.md) for extra dependencies. A sample DLL filename is not an R30 capability.
