<!-- SPDX-License-Identifier: MIT -->
# Runtime declarations

Enable an unpacked Mod in the official playset. The host resolves each enabled descriptor and reads only its mis/requires.txt to select capabilities. Use one capability per line. Blank lines and comments starting with # are ignored. A Mod cannot select binaries or services by path.

The trusted installation supplies mis/plugins.json. Each script publisher has a DLL digest and a words digest. Install the declaration beside the DLL by appending .words to its full name. Rows contain a kind, word, space-separated scopes, a vertical bar and the exact parameter declaration. For example

    effect demo_note planet|message:string
    trigger demo_ready country|

Use effect or trigger for simulation, text for a text callback, world_effect for a world-bound presentation callback and page_effect for a page-bound callback. Local effects require world subscription. A film-only companion declares no words. The host checks the loaded image, ownership, scopes and registered batch. Missing or invalid required declarations stop activation.

Resource names and streaming directories come from installation data. The mounted origin still has to match the selected Mod. The platform integration and game profile are separate installation inputs. Content edits and folder changes do not require approval files or a host rebuild. When renaming a folder update the external descriptor path.
