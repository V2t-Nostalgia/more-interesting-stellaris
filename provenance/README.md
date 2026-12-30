<!-- SPDX-License-Identifier: MIT -->
# Source manifest

[source.json](source.json) maps each tracked file outside this directory to the SHA-256 of its Git blob contents. Paths are relative to the repository root. The build and the game do not consult this inventory.

The Alpha tree includes the [Windows runtime sources](../platform/windows/) and fixed data for the supported game build. See [Source layout](../docs/SOURCE.md), [artwork credits](../distribution/ART.md) and [licensing](../LICENSE).

## Earlier source snapshots

These notes describe the contents of earlier revisions. Each manifest digest refers to the revision that introduced it.

M-029 R25 d2, derived from R23 d1 and the M-037 R2 integration. The 56-file source manifest is pinned by this commit. Its parent input was a 53-file candidate. Only the candidate sources were imported.

Manifest SHA-256 5e0c7150b249221b9131e816ff827a192215087551b44d25c9b4f354dc3880f4

M-029 R27 derives from d2. The 58-file manifest adds core/planet_start.h and core/planet_start.inc and replaces core/startup.cpp. R26 supplied test fixtures only. Experimental providers and declarations are excluded.

Manifest SHA-256 8a77516adc2024d5a8dcb9c1b5814a5d31431aa524fda86ca34c25379d977e37

M-029 R28 is derived from R27 and integrates M-034 R9 and M-038 R4 dispatch checks. The 60-file manifest adds core/joint.inc and core/views.h and changes nine files. The experimental provider and the laboratory input declarations are excluded. The default and optional group builds do not enable the internal joint test configuration.

Manifest SHA-256 045eddd3f9bd3ddb2f0b767ee2702984f1a135a38f09f61d1762f6804f286021

M-029 R34 K builds on R28. Three internal headers add binding, per-window refresh and withdrawal. Five files connect admission, dispatch and lifecycle. The internal page configuration requires a platform provider and stays off in default and group builds. No game-specific provider, demonstration data or harness is included.

Manifest SHA-256 f6ecb89d65cac980abd846f5963b4c836af1b713d9e71e7cc74185db4cb6ee94

M-034 R11 follows M-029 R34 K at 74098e031ea57c69907edbaacc64978b6501d3d9.
The 65-file manifest adds two complete license texts to the 63 original
paths. The MIT text is the previous LICENSE verbatim. The MPL-2.0 text
matches the standard text in fqdn 1.6.0 and pikepdf 10.7.2 after LF
normalization. The license index and SPDX comments record the split.
To reproduce the prior manifest and file hashes, check out the parent
snapshot above in a separate directory. Its original bytes are unchanged
in Git. The build commands and installation layout are unchanged.

Manifest SHA-256 b58dee417df0379ffeb2abfbbb1974fb62fa5b6c8198d9eb94fe6821619879e0

M-038 R6 derives from 59f0aa9. The 65-file manifest changes only
core/refs/word_scope.h, core/planet_start.inc and core/words.cpp.
The private host must supply all three dispatch callbacks together
with its verified planet services. No implementation is included.

Manifest SHA-256 0b87de9a4dcd835d717f954d044b5e6b43d81b77a615f355dacc1b21f2502628

M-034 R12 derives from 63f69fd8a1f2e8d390ae5bba10867ca52c4cc5c9. The upstream
M-040 R3 film.patch was authored against 74098e031ea57c69907edbaacc64978b6501d3d9.
Its SHA-256 is 04af1a6f90d76a489a06b502bd842329c373f7fa696eba317ff22d56f4e90072.
The 70-file manifest adds core/media/film.h and the eventfilm/ player,
header, plugin and importer from that patch with SPDX notices. It takes
the startup and media integration from R3 and gates its deferred files
binding in core/files/files.cpp and core/files/view.h on a trusted build.
CMakeLists.txt retains the optional plugin without the external delivery
source input. LICENSE and the root README document the split and format.
No delivery implementation, test setup or media asset is included.

Manifest SHA-256 a09dd1112268cd551ebeaaca79db7350e6e996ed7c22f7f4a3ecad6f0404b41e

M-029 R35 follows bad82f1987cf059e1c209836dfdeeabd8dec6bd2. The two
changed sources, core/life/bind.cpp and core/page_start.inc, were unchanged
between the tested parent 59f0aa9 and bad82f1. The same patch separates
closing the active page from unregistering the module across worlds.
It resets the binding only after successful world withdrawal. The manifest
still covers 70 files. No sample transport or game binding is included.

Manifest SHA-256 c4750e1acbbf10a3bce8801effba1d1ffd3f4ec25403e3f46ac686ac76703042

M-034 R13 follows 6972c9f5d2a8792f9b5c30af7d60cc1465e9e376. The 71-file manifest
adds the MIT caller core/tests/hello.c, adapted from the project's earlier
MIT Hello C test (SHA-256
7ebc42c8acfca62c51cd668283ba365d58a0dde1eacfa07410367d93f1dae913).
It loads the installed sample dynamically. LICENSE lists the caller and
core/include/mis/mis.h changes only comments. The root README adds the
offline check. Hello, build targets and the SDK layout are unchanged.

Manifest SHA-256 c17999a90718ad00b23baff70189a4c7ac3fb6a0b58eb47068bc07522bb8cdfe

M-034 R14 follows 1ea10b4213c742eccda8327a296a5f1e982a5e57. The 79-file manifest
adds examples/beacon/. Its beacon.c and the six Mod files are byte copies
of the M-029 R36 author source and final paired single-player inputs.
Those runs used the default host at 6972c9f. The guide adapts R36 L3
and L5 and adds a separate target-selection example for another save.
That alternative was not part of the recorded runs. LICENSE explicitly
covers the example under MIT. The root README links the guide. No save,
binary, deployment script or platform binding is included.

Manifest SHA-256 68b82847374571cea4822bf1f2fd6b4f2d8ba20003301f2a60397a4a0c44ff8c

M-034 R15 follows 7a63421881e1671efb7a3ff223aa52ca3f0fb59a. The 86-file manifest
adds the examples/orbitpost/ tutorial and byte copies of the six Mod
files used in all six M-029 R37 single-player runs. The guide adapts
the R37 L3 and L5 notes and recorded results. Those runs used Hello
from 1ea10b4 and Beacon from M-029 R36. Each plugin combination ran
twice with one Mod. The alternate target selection is illustrative.
LICENSE covers the tutorial and Mod under MIT. The root README links
the tutorial. No plugin source, binary or saved game was added.

Manifest SHA-256 a837a742188fca9642bcffa193d44f9ff81260cd68bfa34b8396755125e0f365

M-034 R16 follows 16fc29b677bfd3b3139a792c4e834c7d2728eb94. The 87-file
manifest adds docs/L3.md under MIT and updates LICENSE. The root README
links the guide adapted from the MIS community L3 notes. Declarations
come from core/include/mis/mis.h. Contracts follow the registration,
dispatch and provider sources in core/, the C caller in core/tests/
and the three existing examples. No ABI or installation changes.

Manifest SHA-256 e44efbddadb60e8e5fbb11ff0fd119918e375ff74b8bec49573584267259ecd6

M-034 R17 follows 37cc74adeb92562f08e4bc7f58d252877cb6412b. The 99-file
manifest updates LICENSE and adds examples/harbor/ under MIT. Its eleven
Mod files preserve the M-029 R38 inputs byte for byte. The guide adapts
the R38 author notes and eight single-player runs with the host from
7a63421, with or without its Hello plugin. The common definitions match
the Hello example. Local paths and the third story are illustrative.
Only the root README links the new tutorial. No SDK or build changes.

Manifest SHA-256 25dd84c41a708fb08fb87aa2bde350f52b598ec09dfdf25e18d302edaba4234b

M-034 R18 follows 03373a27507b34536975e7155a48f28991a15354. The 107-file
manifest updates LICENSE and adds examples/eventfilm/ under MIT. Its
single-window Mod adapts the author workflow and ordinary event structure
from M-040 R3 with new keys and original Chinese and English strings.
The earlier two-window runs used different content. The guide follows
eventfilm/import.py, the player and src/event_media.cpp. No media,
generated assets or game bindings are included. The root README links
the guide. No importer, plugin or SDK changes.

Manifest SHA-256 a88b04277a3f9d167c866b3bd2408e5fcdc0e024459170ec142cce69275e7f79

M-029 R39 follows 72c6f5c6ae42eeddee52aac8b4dbb7df05033efe. The 107-file
manifest updates core/page_start.h and core/page_start.inc from the R39
product patch tested on 37cc74adeb92562f08e4bc7f58d252877cb6412b.
The intervening example commits left core unchanged. An admitted publisher
may synchronously retire a page after withdrawing its image, preserving
the world and occurrence watermark. The default single-page path and
public ABI are unchanged. The game binding, diagnostic plugin and local
responder used in the two-letter runs are not included.

Manifest SHA-256 4084bfa1e284c8a09d17f859847c59ef4811d11765fcdb1815d656e1c5d04c70

M-040 R5 follows 9a6ee3efecfdccba1e4f414c22a08386f8ec3d7b. The 107-file
manifest updates only examples/eventfilm/README.md. The single-window
runs used the unchanged Mod from 72c6f5c with a connected host. The guide
now covers MP4 input, the generated still, playback and native dismissal
with and without the plugin. No media or game bindings are included.

Manifest SHA-256 e391368649836f7bfc07978818c7d8d9ecf9bb816fccaebc6194e6ea71542875

M-029 R40 follows eabf126b9865ffa7eeb53ab3a8a8efdc13455f65. The 120-file
manifest updates LICENSE and adds 13 original files under examples/mailbox/
from the R40 example patch based on 9a6ee3efecfdccba1e4f414c22a08386f8ec3d7b.
The root README links the guide. The Mod, plugin sources and Python peer
match the two three-letter runs. Those runs additionally used a private
page binding and build-time observation, neither included here. This
example uses local files for presentation only. No SDK changes.

Manifest SHA-256 4b379e5b4328bc35238999d00489a7372903940d231182a1ebc2a4b5f889cc43

M-040 R7 follows 4cd573b3e37736c5e0d0549206adab299ab27d26. The 124-file
manifest updates LICENSE and two files in core/files, adds inventory.h,
docs/MOD_RESOURCES.md and the two registration scripts in tools/. The
six source and guide files come from the R7 resource patch tested on
eabf126b9865ffa7eeb53ab3a8a8efdc13455f65. The new header's SPDX tag follows
the project-wide MIT header rule. The root README links the guide. Both
runs used a separate game binding and one unpacked Mod. No profiles,
game-specific bindings, private build tools or media are included.

Manifest SHA-256 21a4dc422e1fec0845d58c7a18a5a4f69fc3883402436dc22dfec1a49de36580

M-029 R41 follows 613e48fbe4f834b4b368a359a526c1306456a2ea. The 130-file manifest
updates LICENSE and adds six files under examples/posttext/ from the R41
example based on 4cd573b3e37736c5e0d0549206adab299ab27d26. Plugin sources,
sample mapping and responder match the tested inputs. The example guide
uses the actual sample keys and explains the demonstration delay. The
root README links it. No site assets, private window binding or game
profile are included. No public ABI changes.

Manifest SHA-256 379c74cff4370fa1be869b254b8cf18ff691771b0e20beb7a4de25c3cb6fd317

M-040 R8 follows c6fd9406590141f04799ba44c549bc1f27f7a9e1. The 130-file manifest
updates core/files/files.cpp, core/files/view.h and core/media/film.h
from the joint resource patch tested on 613e48fbe4f834b4b368a359a526c1306456a2ea.
The intervening posttext example did not change these files. The resource
guide adds the text and video composition used by those runs. No public
ABI changes, site content, private host binding or media are included.

Manifest SHA-256 f3f73990049fc01046ddb83baed44807309c02d097eb0db2132e120b988e1a46

M-029 R42 follows 086320f20736a5e072816e0e8c6088b4ba9f2d05. The 131-file manifest
updates the examples/posttext guide, plugin and sample responder and adds
the scripted fallback for explicit text refresh. These four files match
the R42 patch based on c6fd9406590141f04799ba44c549bc1f27f7a9e1. The
intervening resource change did not touch the example or the public ABI.
The runs used a separate host provider that checks visible controls for
updated text. No site-specific routing or game binding is included.

Manifest SHA-256 ee4b9cbc9730af9cf84582fd73e145dfd8e51357d24da9400583d44982d74362

M-029 R43 follows 2d3f2886f924e1ff4a96796614dfc30356b88bcb. The 131-file manifest
updates the examples/posttext guide, sample/mis/controls.txt and
sample/responder.py from the two-channel example. The example shares
each channel across the feed and its reply page. The game runs used a
separate provider for multiple visible controls. This change includes
no game binding, site assets, plugin binary or ABI changes.

Manifest SHA-256 3e937690a43a8c38f51f1422dd46b6a730d3238ea7bcdb49b92f8758e115f84b

M-029 R44 follows a25988c4ebf71d85ffa93e3222902ba0bd3c2f2a. The 142-file manifest
adds the eleven files of examples/dawnwatch from the tested standalone
sample. Its two-column GUI uses a procedural panel and the R43 control
convention. The two Mod runs used one fixed host and text plugin with
separate content registrations. Private bindings, profiles and runtime
artifacts are excluded. No changes to the plugin, host or SDK.

Manifest SHA-256 29539187c5ff88c0ed9a2fa415433dc57270d8d8037b146936aaae124fba87d3

M-046 R1 follows 9246ee7b5944a90895b9aa9ab941eef5f8c0fe59. The 152-file manifest
adds fleet support to the reference and script services, an opt-in CMake
target and the examples/convoy plugin and Mod. The example uses a
separate single-player provider. No new ABI slots or default dispatch
routes are enabled. Private game integration and saves are excluded.

Manifest SHA-256 b9f6036da735af83d032bcd67264b6e0e8f3f432301546fac368480585c06200

M-043 R1 follows 3641a7ddda466f1bf38133a703e66e1d722ee67f. The 164-file manifest
adds plugins/input/held.h and examples/helm with MIT notices on the
C++ sources. The two-leg exercise needs a separate input and button
provider. The private test driver and test scenario are not included.

Manifest SHA-256 75d9f9669d9e7551fcfd656fb72353988f96c7c8fa74efdc89e7c159cdfabb8e

M-041 R1 follows 059f6104c02d6cabbb927b9cb4699fdb4ce1aa32. The 183-file manifest
adds the plugins/lua sample, both Mod examples, build and test tools,
license notices and license index entry. The VM is built from a separate
Lua 5.4.9 source tree. Only the relay example was run in the game. The
local token is process-wide and is not persistent or a simulation input.
The default host and ABI have not changed.

Manifest SHA-256 ec812e63f9f7cb7b5446723c4365b732a81e7af57e20d7694a250005143814ff

M-045 R1 follows a15e9969aa01c55d96721841aeb84d9a1df52e1c. The 190-file manifest
adds the seven files in demos/galaxyinternet/news and a license index entry.
This is a deterministic local authoring example. The in-game test used a
separate predeclared policy option. It did not exercise the vanilla policy
menu. The base site, test driver and game-specific provider are excluded.

Manifest SHA-256 77ab764e8c61f1aa25f550b2ff322729bdaa2cfe7b18ef752189f8bcc8e73740

M-042 R1 follows 07bb52b61046c382d5d7cb10150cf540f93e7219. The 201-file manifest
adds the eleven files in plugins/camera and a license index entry.
The sample was played with a separately assembled local camera provider.
The provider, game assets, machine-specific bindings and lab are excluded.
The standalone check uses an in-process test double and installed headers.

Manifest SHA-256 fa923cb04f8d167bdee4b46d656a3fd5e17a2cfc62b1f48ca189f018b58a4ce7

M-046 R2 follows d6f36298d9dd27beff588252877ca41d6b3dc841. The 201-file manifest
updates seven core files, the Convoy word declaration in delivery.cmake
and the example guide. A separate fleet provider was linked for the
single-player test. That implementation and the lab are excluded.
The default host still exposes its five base functions.

Manifest SHA-256 4ab44a8dd0142ea0d63f35fe9824629c4aee6fccdc93d6b157c1a091269d3ab5

M-041 R2 follows fd2c3d8700a0e5d4d8e01a23d64ad295bd05fc01. The 203-file manifest
adds the Convoy script and fleet probe, and updates the Lua plugin,
build, tests and author guide. Both gameplay cases used the same DLL
with a separate test provider and different Lua decisions.
Neither that provider nor the external Lua VM source is included.

Manifest SHA-256 f07630c569df2bdc948eadaf300b4eb7959865daa03cb944d74616bb0e460fb4

M-042 R2 follows 09fd54fe4bc11230f3ffc0ea589d4861679edfe4. The 203-file manifest
updates six files in plugins/camera. A second shot may follow the
first on the same planet, using one local clock and one restore.
The game-specific provider and the lab remain outside the repository.

Manifest SHA-256 830331d4e989994e3a5110466bd6a413e9a947fcab891c9a160b97cf3329e12d

M-043 R2 follows 34f152887e4fe1874545446fdfb0e0f7fa8496b1. The 204-file manifest
covers five Helm example changes for repeated helm inputs relative to
the ship heading. The game-specific input and heading providers and
the training session evidence are not part of this tree.

Manifest SHA-256 6e59a67f3bee2fd2223d21fdf998143dd61ed032c9021dfeb1d8374f8ca90764

M-046 R3 follows df1b54011443c9309fd71bf1c2863364c9bee1f5. The 207-file manifest
adds a Lua Convoy walkthrough, an optional publisher-selection patch
and the decline variant. Native Convoy stays the default choice.
The external Lua DLL, isolated saves and game provider are excluded.

Manifest SHA-256 3916becafe8dd276a215095154e0590eda157fa30f83a776741d5d02cc3417fd

M-044 R1 follows 2280736933c8880faf7ed4aa5c9d82467deebdf4. The 215-file manifest
adds eight files for the Movie Stellaris two-shot editor and a license
index entry. The planet decision uses the camera plugin from M-042 R2.
No game assets, camera provider, startup fixture or capture is included.

Manifest SHA-256 accdeb48b30510da2afa15206e7976cc0f1ff97580dca98355082b7c66942c6c

M-045 R2 follows b4b7ddea167fa05edf3efc9a92f54389d6432c8c. The 218-file manifest
includes a planet decision to reopen GalaxyInternet and the revised
news assembly example. Policy changes were made in the game menu.
No game files, logs or site lab are included.

Manifest SHA-256 11a90c5b47c729e21a7250d5d59f518c5e18705da5243c8cd8b20fff59586039

M-041 R3 follows 890a3e13ed609e1b7a49febfba9f37538aab8849. The 224-file manifest
includes author-declared Lua fleet actions and Academy training.
The optional Convoy decline variant, guide and link from M-046 R3
were carried forward to the new named-table format. The independent
game provider and Lua runtime are not included.

Manifest SHA-256 1630223c7d2e68f7ed9d2c0e8959d900a9c9fb2b04840a06a636fba5071beace

M-046 R4 follows 77bcb6ee023f7b8c685fdafa9644535c205f87af. The 226-file manifest
includes the two example layouts, staging script and guides. The dedicated
test host selected one of two approved packages before plugin registration.
Its example-specific core edits are excluded, as are its game bindings,
binaries and saves. The default host is unchanged.

Manifest SHA-256 9ef0044cc7c714292b4555d722ddab9cfc111b9874d2aec3d25b57a27a39018e

M-042 R3 follows d0f8ace8f73f8972541b2c941409f382b881847a. The 227-file manifest
adds the local ship follow component and updates camera tests and docs.
The game test used a separate native view provider with the Helm example.
The provider, controls and game telemetry are not included in this change.

Manifest SHA-256 3fc486a1e9319bce42f44d5244a83dda2fd37e886e4d2befa5b4a8b52ebe1791

M-043 R3 follows 96a852e4fcedd0ae686ea422b8d91bb952f8cba7. The 227-file manifest
updates the single-ship sample, receipt checks, controls and tests.
The simulation adapter and directed key harness remain separate.

Manifest SHA-256 5c0987c114ed3dccec3ecc9963ea939a16c152601b6823050dd57ef13ec6d8d4

M-041 R4 follows f2c87bf1bf4f6a4803fcaede7ba0c38c7d9dc8c7. The 229-file manifest
moves Lua entries to mis/main.lua and includes the read_file probes.
The two-pack staging guide and script use the same layout. The controlled
game adapter, runtime binaries and save files are excluded.

Manifest SHA-256 c0abaf3692514a242510bc16091e0ad9c99117d6a50a3b9b5fa554457846e552

M-044 R2 follows 2ecf62ff0cb23702e157d84a1f5e845141186f45. The 229-file manifest
updates the Movie demo, its controls, localization and instructions.
The game camera provider and the capture harness are external to this demo.

Manifest SHA-256 44ef7e1134a8222099ad0644a945e36c513dd903a76f89882b3f9b7caf78e023

M-046 R5 follows 641c7a94dd85f6206a871bf10e9efb00bbc4ae0b. The 233-file manifest
allows a verified provider to supply an expected registration and keeps
unrelated local scopes usable. Includes two example declarations and an
assembly tool. Package selection and game-specific providers are external.

Manifest SHA-256 65208bb3d04805ec9db847e25a7da6316fac22218ef3e712c54026ddff3320e9

M-029 R45 follows 7527c32c2c00675c5f5c9f454b532a290c272491. The 235-file manifest
adds a reusable page text helper and an optional test to posttext.
The two game providers, their controls and recorded payloads stay external.

Manifest SHA-256 36a509f840f76c77788f706a76d65685a53363eb5c0d0b597d85bc4b18119509

M-045 R3 follows 874e31e7fee2a1f75fe030851ea3c95eabf00d1d. The 246-file manifest
adds the third-site example with a local responder and packer. The base
site, other authors and native text provider are separate dependencies.

Manifest SHA-256 9896b986a1c2064aea1befec3da73fbd9db03a550d98cc845c6a27b2623218b6

M-040 R12 follows 82120754c8abe7eae30e8c7c32ba94e177a3c657. The 248-file manifest
adds an author-side conversion example and its instructions. An existing
feed layout and its responder are required. No video or launcher is bundled.

Manifest SHA-256 e4528293c2ad3f65bf73445424ef1bb9ae25aff0f17fa18014e3786d1dadcb87

M-042 R4 follows 45f0692fb2cb9ab3cbae1f6eb2e31986129972f5. The 248-file manifest
adds a rear view option and local camera checks. The native view provider,
steering harness and flight captures remain separate.

Manifest SHA-256 ec185e903b914cf1cd7e2af993d865ad2e34e2b9619b62e20cde14cdccc22c12

M-043 R4 follows 7c140fabb2015ae758e5b63f37285d238504e91d. The 251-file manifest
adds chase controls, tests, a hidden marker and integration notes.
Camera bindings, game input delivery and the recorded run stay external.

Manifest SHA-256 81c7949979fa53f16b3f8be790bf4dc9aec9bc2108d1a23c24b51bfe715b37db

M-045 R4 follows b2278d3a731d06d21e4dbe77fa3f46e559de1334. The 333-file manifest
adds the base site, two neighbors, their artwork inventory and local peer.
The kit reuses the news converter and the separate Tideport example.
No recorded footage, game client, private provider or launcher is included.

Manifest SHA-256 9d7d3aa259c7f9895de6806d175137b686c888e4deda5bb9d4347e30eec2e4a9

M-040 R13 follows 14d194563385be77603334dee3e6913455c3daed. The 336-file manifest
adds a declaration merge helper, usage notes and standalone tests. Each
source is verified separately by the host. No player material is included.

Manifest SHA-256 b6fdf6305fe305eb7bc7a58d098792fb3e9cd3b66c4f4d03b5e106175e2ea3b3

M-045 R5 follows d631eb180b39241be7f4b16a78e9f222a026af09. The 336-file manifest
updates only the example checker. Reading an unavailable response now
shares the original deadline. A malformed reply still fails immediately.

Manifest SHA-256 340a611d300a5246f67a78055f7da36ddd994e5516f3756fa3e78ec5d012ea55

M-043 R5 follows 6cfc0aaa9c057e03d6eb07576fca2f9be512f52d. The 336-file manifest
covers the helm sample, button definitions, tests and author guide from the R5 patch on b2278d3. The local training save and launcher are excluded.

Manifest SHA-256 d16d3c1df1a810bdc348a80248cd17557a19cc0ac01562ad337e9368864ce8f8

M-044 R3/R4 follows 9efb2881c9f6296b3791b265d4b501377705901c. The 336-file manifest
covers the Movie example and camera port from the R3 patches based on 7c140fa, with the matching R4 camera check and provider guide. Local game binaries, private adapters and footage are excluded.

Manifest SHA-256 e3bb44f04816c654b23ba434cf26d4a14754dc30b6f5feaadbb4d4370093bca1

M-043 R6 follows bb6afa108d82e2dc9c80aa9f5750dae3c1bec50a. The 336-file manifest
covers the reviewed candidate from bb6afa1 (9 paths including removals).
M-043-R6.patch SHA-256 b2b435ed32e8219f5f90334648200c343f29f9259efde8c2e8b8a51618e3b8c2

Manifest SHA-256 cb46653a17f7c698d2c7d1e15b479a9b808c85566a8518cef53e622b614d4775

M-034 R19 follows 3bef8f1fc90934ab7e8567d2c65516054d303f33. The 336-file manifest
covers the reviewed candidate from bb6afa1 (2 paths including removals).
window.patch SHA-256 419e97c0d4645e3b589d419ce27a65dc536cc9458d00126f275b0d6bc7d35cae

Manifest SHA-256 6c02162faa21e8a5769bd92fe72be891a52ec2fa1445affbb6a6a405c54b5f13

M-042 R5 follows a5d78f0016173340ac9e8a808ef7264554a7114e. The 338-file manifest
covers the reviewed candidate from bb6afa1 (2 paths including removals).
M-042.patch SHA-256 3bbc07111580ff5a27829335e12bbace14970c543a79f0aedfbc78a6b4cdb7a4

Manifest SHA-256 9abd7b30a224b85de6b8401558d31afc858e4564a12359dd698f74382be276a1

M-044 R5 follows acd800b2d8b6fa087537acb138d09261684d27cf. The 339-file manifest
covers the reviewed candidate from bb6afa1 (9 paths including removals).
camera-arc.patch SHA-256 db00409a8519d5e4e8768b24ce3273465f3dc89f1bee547f251fdb61a538ed5f
movie-departure.patch SHA-256 dbafdfde7855752b8c367c5eddcd25633aabaa5054db30ae80ca9c832d8844f2

Manifest SHA-256 f5bdd6b51fab139a09167807af145db625e243b32a8b6ffd9159f1a9a52f9a35

M-040 R14 follows d42dbb44993b530558ef243cab761221a76cc082. The 351-file manifest
covers the reviewed candidate from bb6afa1 (12 paths including removals).
eventfilm-sources.patch SHA-256 53d08862c7e38967d762cd6b313ad5d446dc07c125b6d4bd21edb69fefef97a3

Manifest SHA-256 e34f8cc5bf5326e3d1fd0cc2ab972e68a5dd5f4f0ba334c32a5e6eb7197a0488

M-045 R6 follows 2891fd5600f08fe54268b7003a1c06f7644c864c. The 361-file manifest
covers the reviewed candidate from bb6afa1 (13 paths including removals).
directory.patch SHA-256 aa4205321c8c48f6285973355bf1e6ebd05f6b83f668d84284274f946906d3df

Manifest SHA-256 f634ffe92ea990fdf10e9ab4758737c6c2825d0b7a09223a16c947c69681d341

M-046 R6 follows 6f8d10e37c57eccb19100b2afd3e53fe24bfcc21. The 362-file manifest
covers the reviewed candidate from bb6afa1 (6 paths including removals).
fleet-content.patch SHA-256 fb99b58aa7346d6860e421ee1384d5144cb39d8e8d80a16c47b52476b5802014

Manifest SHA-256 38b8054af1443757d1d84088380452e4baa15e8e7e80fc3c5cbf97244298a86b

M-040 R15 follows 8a4c4b3623a76e96eb9692b07c1d74fed412afe0. The 364-file manifest
covers the reviewed candidate from bb6afa1 with M-034 R19, M-040 R14 and M-045 R6 (2 paths including removals).
integration.patch SHA-256 614788f316e773491661045df0b03c051a25a5d3346f4ffbe3991dc6ab77aa21

Manifest SHA-256 6ea54fbc02d81766d3e3f08e1e929e3b7f981d8067412699061992e2ad0165f9

M-043 R7 follows bdf1fb91fb2c53263c3a4d8bc3d20c1bcb09fd29. The 365-file manifest
covers the reviewed candidate from bb6afa1 with M-043 R6 (5 paths including removals).
M-043-R7.patch SHA-256 15ed1fc75ea08992d4d17553ab7e3ab9c90326d2efab6b9d501b0371e895eb0d

Manifest SHA-256 1bc13ef63c7521c1451ab3123fa86f2f0793d8dff05fb39a00c6a1ced8f2d45d

M-029 R47 follows 09e67be9827794297e112b1baeb012b30264fb53. The 365-file manifest
covers the reviewed candidate from bb6afa1 (8 paths including removals).
joint.patch SHA-256 0bad9e8964bd0d5c8bfeaeedefb4ea07d4ac145bb071c983f95ba54f656cdad7

Manifest SHA-256 5b15ca89f90fbe63cdbdbe305a8cbe0d5e183ac8df5c8901a82c73d73d6fd607

M-040 R16 follows ce379a0b58c7353022d1dc3c86dfbcf0d2bf49d3. The 365-file manifest updates four internal source files for delivery without film declarations.
optional.patch SHA-256 b5491726e772940f0cd9e6157283569c1a181086037d96ca6071588e57fa7d89

Manifest SHA-256 f86d71d00cd29c10eee884c6dcf9a0babd5854070196e691edbafe42fa38c6c2

M-045 R8 follows 680ff4bab8ffc69474171b94cb74331200e27c40. The 369-file manifest includes 4 reviewed paths from ce379a0.
playset.patch SHA-256 9b40b9baee7e596a78320e2e4001306054d098a42a69d2a62368182f30d75eb0

Manifest SHA-256 13ae5947745f6d9caebca5af38d9d53f2f566bb55a8fef053198b579bec9a07c

M-044 R6 follows 82c588e3383778765ce44a6f915a1c103096b952. The 370-file manifest includes 4 reviewed paths from ce379a0.
director.patch SHA-256 585495734cc26418412c5d8e336c25e73a657234b83c45d3b18a98ac8584d5c2

Manifest SHA-256 388e8635279575dd60f8cd7e43169bea533c6b12615fb7d28a5a6edc43645218

M-046 R7 follows 3ea18fe9345492ed5e496d7d772048bf8c0b8fa0. The 372-file manifest includes 7 reviewed paths from ce379a0 retaining the 680ff4b static capture condition.
atlas-combined.patch SHA-256 16e3129344abd7e9c14dd97b27c22cee76088857399c899898affe53f82959a1

Manifest SHA-256 86f4a39df56ce4bac08db8994e0a5fc3b08d9e3a752cedfc7eb61fa985d69442

M-032 R5 follows d83c781e9365d8b233c6d72134ec39a2eee1c82d. The 375-file manifest includes 3 reviewed paths from ce379a0.
follow.patch SHA-256 7a90c3ad7e48899f89de1e18a7a5eadcba6cf269b17a2772b4c24b8d3a2933ac

Manifest SHA-256 aa565996421950870110a5282295c0f7813e89c03bb520ef8dd983f1765a8029

M-034 R21 follows 401190cefee3b133c985e86b5a120e4924adbbe3. The 383-file manifest includes 9 reviewed paths from 680ff4b.
letter.patch SHA-256 fd5afa58743dd28b2c3fe6c570b2ccdd6c9ef951c15e7802c066e4c1aa6fd521

Manifest SHA-256 d5b35229a42970c5f6db9c496381fd7e55c64305935a2ac9881e9dbf6bfcf3c1

M-038 R7 follows 758624458b03bb94364893526ac159cfd02dec0a. The 383-file manifest includes 6 reviewed paths from 680ff4b, retaining the M-046 R7 fleet publisher list in startup.cpp.
host.patch SHA-256 0e3abe0e714bf770a26cff45679ba0da36aec1c9def813172db35d31f2e316db

Manifest SHA-256 f268849b30df0f75993065165ea4aaaa0d1249082f51c9feaca46a142211b5a3

M-041 R5 follows 8b054382914804a88d81a97535dbddeff114f321. The 386-file manifest includes 3 reviewed paths from 09e67be.
story.patch SHA-256 9cd89157ce07679fe2379a2cf35d81af512b0268c9895a34107cb9a142ab9348

Manifest SHA-256 7be508424c48a051d108cefeb951baaed2464df11c6e24bd4d6f3ec0fb0c5bfb

M-041 R6 follows cadfd0cc5b2e29d3c5b313e00cbdaf3c75d5ea4b. The 388-file manifest includes 4 reviewed paths from 3ea18fe with M-041 R5.
submit.patch SHA-256 52dd50b5324923f071b0e23135c48a7d04181554f94b7261b5a3f2340517f5f9

Manifest SHA-256 26176d865614e5a31b22e0fd105ec2b058d87a5676793209ffc8b69b2bc0b2e8

M-046 R8 follows ca0e58130d1f457ccc900bef5d60d8e2ee5e2d25. The 390-file manifest includes 2 reviewed paths from 7586244 with M-041 R5 and R6.
story-results.patch SHA-256 572a96fbe516ee3efcc3fd213f3cfca12237d5ca911b448f907906485e771eb7

Manifest SHA-256 f514f922129bd83eda7d87642b0b5e9902540380bef56e2bb0852942c8beea5c

M-042 R6 follows 9661bb74c28ed891396bad62ba91807698a9923b. The 395-file manifest includes 5 reviewed paths in the 401190c deck series, step 1.
01-M-042-R6.patch SHA-256 4966b7658003912e60e037c63a0e583960db79c279232e6df15275973d645066

Manifest SHA-256 f42564aefadb2c141f7b8f286ab0db34c9c0aa6d2817e258e8bb1ba2a00b9803

M-042 R7 follows 1bdaa8eefc71d9d8097641a0713a3cedd7ca9028. The 398-file manifest includes 3 reviewed paths in the 401190c deck series, step 2.
02-M-042-R7.patch SHA-256 ff0ccccd846e4d6443b35478b6e09c478ae9d670fcafc9b8acdaee8106cdefc6

Manifest SHA-256 f72338a3bd9c3c62591e5182209ca4f92c7ec8f1c0bb69970d6910683a69b48a

M-043 R8 follows 5ff39c91c8863171904131225f3363cadbbc76ff. The 399-file manifest includes 7 reviewed paths in the 401190c deck series, step 3.
03-M-043-R8.patch SHA-256 5058a86e6db16840cce546df4a03c0259959a382396e03a969bd732cf2d156e4

Manifest SHA-256 3bea0d92db75b9f334a5193a4fc0e1ffaf12d099675a9f379f84c796ceb1ca30

M-042 R8 follows a3de8e312099bbae2f067485fc9006860adb7a6b. The 406-file manifest includes 7 reviewed paths in the 401190c deck series, step 4.
04-M-042-R8.patch SHA-256 6f0cbba486eba5b4a07437f49fc944a8cf26dad4b9a2790be9301072b4b3f2f2

Manifest SHA-256 31d1f7eaf3adef9270bb347b204557344d1d03921304403738af34d4a8142d13

M-043 R9 follows d378a0f3b574ad86c9fdda0327531ecac263ba11. The 407-file manifest includes 3 reviewed paths in the 401190c deck series, step 5.
05-M-043-R9.patch SHA-256 7649e6043fc51242cda85421edb54e627322fbf88f820dec7890a548d8d21da9

Manifest SHA-256 89cbb758ced5d95204ec66615a7c379c67f6c9084cb4e15e7e09a7f284cd505a

M-043 R10 follows 593ddc33fbd694efcb00be6b90fbaab7b4e8ee70. The 407-file manifest includes 2 reviewed paths in the 401190c deck series, step 6.
06-M-043-R10.patch SHA-256 e1b2ead1501aff84d92eebb0c722fb22b9b75fd622ed9abd8b8527bed535aecc

Manifest SHA-256 3b19af475bef179aaacaba25cbea81b4ca3a68ccd3dc4aa5b4f4fa0f010d9516

M-029 R50 follows cc08fa169db91232e8d9575cb5cb7b9728c71cda. The 407-file manifest includes 2 reviewed paths from 3ea18fe with M-038 R7.
product.patch SHA-256 1086fa72cab49abc085cec4f1416e15b2963339ebd8c719ee61e6c23f47614ce

Manifest SHA-256 d8627d9372883d29e68a8bba1a9bc1cc270c48947f15b8e987ae0749f70d1c5c

M-032 R6 follows 40741455b94490ec7fec60bc731c2abc084f89f8. The 409-file manifest includes 2 reviewed paths from 401190c with follow R5.
bindings.patch SHA-256 e3b69dfa8f262751728db4a82a128eda2cc7dc6a4b62c0f4c8e027dae14edd94

Manifest SHA-256 37e1819c2f462d2c95f6334467d9bf75ca8e3db53208d86c153a1ad00c07c2dd

M-040 R17 follows 3ae92674b080bce9f5bc3a6cf0d1a10e92aeeb25. The 410-file manifest includes 1 reviewed paths from ce379a0 and M-045 R8.
review-install.patch SHA-256 73fcb232eb5124c3d3943b6c657372dcb78111bbb62cdc39a176b1e86fe7b300

Manifest SHA-256 5e046d23d0e2d664434f42711c72d0660a3ca603bc479d4cd30e04a14b20bea7

M-038 R8 follows 48385c1911967a170cfc2d0d64d394f222ec274c. The 410-file manifest includes 1 reviewed paths from 8b05438.
host.patch SHA-256 b075117205564e9b24f6ea2020dbe1c168fc05078b254aa111f64552f8c80e16

Manifest SHA-256 9cad73504720b1186adb05c7e4aaec210bec4978c51c836254684542c6d298fb

M-040 R18 follows 97ab0c28cc54a9d37f84c78888de4b0e041dfe1a. The 411-file manifest includes 1 reviewed paths from 97ab0c2.
feed.patch SHA-256 caa57ec9f1d76adf8530cb0ecda6f75a23267bc8218e23c64719602540249778

Manifest SHA-256 a282daa37db6de56a159a9166c794beb70ef2fb10d9a502a8d5071d7574d8e2d

M-042 R9 follows ae641be2915f7d83b7c932b6f15e7f4daae53e89. The 415-file manifest includes 7 reviewed paths from ae641be.
atlas-r9.patch SHA-256 b9f251e447916a4a89d7300b6addd31fe87dc12ced5ab257832bb42531931633

Manifest SHA-256 8ea3c30e5dc84a41f20745b4df5006d57253b57d212dade98009bd07fd7470b8

M-038 R9 follows 6694a260c27df026adddedd8f49e606cd51b844c. The 416-file manifest includes 7 reviewed paths from 6694a26.
atlas-peers.patch SHA-256 8d02c6fd8d7a3b40298a3880150e9db9653074e248dc4d90d2b0966eb64eae64

Manifest SHA-256 3e137f0f05ce47db501af84d1a262ebdfcd63998eeb1ed1620856d25d39bfded

M-043 R11 follows 7850ae933c55b373b78ee5299b7e0ffccc5c3866. The 419-file manifest includes 10 reviewed paths from 7850ae9.
M-043-R11.patch SHA-256 338a9248b092ecda9a4a6e06867ade38342763a8222fb11c91048c31b767492a

Manifest SHA-256 f79a2e1021f71b12c95772dccc3230ae175db55beba8d85193f9d4b597ae40e0

M-048 R1 follows be0075ce809936800d8373ac422075df35bd62e1. The 424-file manifest includes 5 reviewed paths from be0075c.
news.patch SHA-256 6a548019c149534070240d739d5fe2962eee95d4363d5a6b177051e14b887df6

Manifest SHA-256 84b5c93d00b4a6f0625f37921d755baf7d4e45863775c43a193fb78d4311377b

M-029 R53 follows b9fde9eec4278d280209bb9d0ae6ca1290263f2d. The 425-file manifest includes 3 reviewed paths from b9fde9e.
product.patch SHA-256 894adfe2b7c582e1c91e510e4c0b4c26a978e0f1e5d1b80fc1220611d439754a

Manifest SHA-256 f9637e4bebf57024ec573dd76965b5cf21aec2f029318badb67e192f53aad5f4

M-058 R1 follows 28fe2145d3d6d263a588d11fb8c3decba6a6b23e. The 425-file manifest includes 5 reviewed paths from 28fe214.
mailbox.patch SHA-256 1c4fb2414797ba9d9e36116e9a309fccf86267e0fff24314b7bf73b388ed53bb

Manifest SHA-256 197a29c27bc6d8f884232ac1b5454ede18a82b856f13ad8132fb868ce3219450

M-058 R2 follows 6f7b42b1e7876919ab94c6c05a20d5aef9da88a5. The 430-file manifest includes 7 reviewed paths from 6f7b42b.
mailbox.patch SHA-256 4935042b35bde1fcc88255555e5b43fd823a44703d2ddaed86480079eb962fb3

Manifest SHA-256 4da73fe8b7db1a0b282a00db2051a3c62763c69765d761c32cdf17f355bf2f7b

M-058 R3 follows 159d9a27ee1c55b4d225a7b2c305857b707866ad. The 430-file manifest includes 6 reviewed paths from 159d9a2.
mailbox.patch SHA-256 fc0465f68f60a54c7973ad52ae9f0d56c5878ebd0bf740bea11790dda5120fcb

Manifest SHA-256 c276f138cde2f4828edd03e2697be0a7d154491fb8e04fdbdba0ae981e3db00a

M-024 R11 follows 28e64ab9de9567cf562ea4cbfd37ffa487428e6c. The 440-file manifest includes 21 reviewed paths from the driving sample against b9fde9e. Omitted joint.md, corrected usage notes and added two MIT identifiers.
M-024-R11.patch SHA-256 2dae49d6e630845960425d2f3f4edfaa8d603a30a489cec178e64019906e2ee7

Manifest SHA-256 0d24192bf6600d7f7f7b502c05869a9a57b98f02407d31a0127629d4ecda3172

M-056 R3 follows d98b1d7125a3fe5269dbf1bc7d3396eeeae6d92a. Install the SDK range reader and standalone multi-stream player. 15 files from media-v3.patch, 445 entries total.
Patch SHA-256 442b56750a9d7e04ca810237476d85ef2f712913f5b6bef38ba5811cff55dfa6
Manifest SHA-256 6c892eb711f6aebde54491006e82095776ba61248ef59f9c0e239d4d3656cfd5

M-064 R4 follows 61550eaa576f8badfc0fdfe32ed6287f66699559. Install combined script and media SDK without camera or demo dependencies. 44 files from standalone-language.patch, 481 entries total.
Patch SHA-256 adab96881063e1c1b057d69447b9b5d289d51ecf762efbfea10b8fc6afbeb023
Manifest SHA-256 89f91dd216b21bdc3065a92880c29e9edea63ed5b28053d96b4c3290b5440ebe

M-068 R1 follows 7d4f85ff322b0beaf25c55967eb495ac2c2b6a8e. Export role-bound camera projects as ordinary PDXScript. 1 files from M068.patch, 482 entries total.
Patch SHA-256 c5ffd250e0755fba7106046fc5db2b03d0fb385e623ffe4b89ae2fcd84329827
Manifest SHA-256 96d4038f5d2044e4f27121f9cca75918d8ba206f3b1713fc7193c263a36d8331

M-032 R8 follows daf49b1cd6ab770357ab0a32e91d754b07b57026. Assemble GalaxyInternet and independent sites from declared assets and source. 48 files from joint.patch, 524 entries total.
Patch SHA-256 38489b6042b2cd08b8b01b1e5f0e2b58520744bd85e863058c30d9e559687ac5
Manifest SHA-256 eee20a208250999aca3468c51d236c64ae94cd3d1b606978d201f438dc430aec

M-067 R2 follows 48eeb0adcbb82dffc6161aa6d20fb13f8c92832a. Decouple the camera plugin and shared viewer from examples and reuse the project exporter in MCP. 31 files from M067.patch, 547 entries total.
Patch SHA-256 5b08b020c30f426c2bfe15d9e8096e8b1f3fd2f0dba0e0c8f3bae40df6005f07
Manifest SHA-256 5c805660272aa7c331c8ab76a44bd6907f35151a37c70668b3568119c3d0bd0d

M-040 R21 follows 5ce9d095c9c8c38dfbbed1550085304edad92391. Separate dialogue video routes and native portrait mounting from the stories and player. 4 files from dialogue.patch, 551 entries total.
Patch SHA-256 aa9f9b5ac5f682939423a9792b0d08fd48c1bec49b01622e301ea39bd35b67d9
Manifest SHA-256 673229ed6cf303defea750eab6f389faf4c22700d83fe07cea43c95539fde01f

M-040 R21 follows 26cd1bab4e243f83ee61ba71ec038a2b967099b4. Add two optional dialogue examples with authored video keys and independent fallback cases. 7 files from orbits.patch, 558 entries total.
Patch SHA-256 a212f381cf810b4e3db5a9ccd9f6d5a1673924ce1ac449826090df37e07e22aa
Manifest SHA-256 2377f821b89a124ed163f125e42523c2752cd22d82c4603ed93f679191d3543a

M-064 R4 follows 1e39396bb85cc568187e9837f88d5e1ef8da8687. Include two optional authors building distinct script plugins against the installed SDK. 13 files from two-authors.patch, 571 entries total.
Patch SHA-256 6957941f00b1a0a0cf48b5e86a2af6e7a278ef37a5727d8f0c29cdb4ea4a8ec3
Manifest SHA-256 87ae94aeb0646c8c4c9dd4ec70938453801c0a720a9e78def530fef670b9ffe4

M-038 R11 follows e081685ab1ccf002d00fb4af5b6d78d1de215359. Assemble a shared Steam launcher from reviewed package inputs independently of Mod and host implementations. 7 files from launcher-licensed.patch, 578 entries total.
Patch SHA-256 25a94d2899e1aa60c1a17a1073a3902a1575f75c935e2e66f8aac9fb8be6c420
Manifest SHA-256 873d25d27b1765e032bc256abb1d6bebe2cb32e8f7d15e3b2d315e80badf8db2

M-068 R2 follows 1d40e295eb8215e29e0d036d0bd6ace307115545. Preserve omitted camera fields during project export. 1 files from M068-R2.patch, 578 entries total.
Patch SHA-256 93d508cd74195c7e5c5cf2cee8a988293ac6fa2f1c0a1c7d3704934da2f44fa0
Manifest SHA-256 527528ed47887644848e814a67b8d5f66843459935a28fb6dce1bc8658fae87f

M-067 R3 follows 8e1d5eb9f4b63181b38cea5edbf897b4f6cf025e. Share camera offsets and relative heading across live previews and scripted shots. 6 files from M067-R3.patch, 578 entries total.
Patch SHA-256 aba954428565df4b9ebf9900e0f24afcc260f6c74f136493345e4497287fe837
Manifest SHA-256 d0837f8c9b6014fbf3ac02ce4055a14e4cc626036b5c68052076b890124fe44d

M-071 R1 follows b48195ae0befb2d4f70147ffbf456f2a265daf88. Add optional native playlist controls and opt-in scalar effect arguments. 3 files from M071.patch, 580 entries total.
Patch SHA-256 b26532166ada610811c5eba56e3be1ad8c5fb944e127b3f922c6f95c4454d2fe
Manifest SHA-256 a758be3e160677d96e703f838d493ec60bf8c7e2a6c764a238ac5e6ae76965d2

M-038 R12 follows 7a20dd5292551697f60777246ceb5380e3c6dce7. Select a verified script or film provider for the single-provider host configuration. 1 files from host.patch, 580 entries total.
Patch SHA-256 7e11a45544f99c761d1d18fe1628b7d9f7d3de7f5c09f3b287f30cf26c9ad148
Manifest SHA-256 75b7cb9ed89c8ef44b8e8f51042aaf0edc7405c84d13eb41931e2c1a781e6685

M-038 R13 follows 33e5b8e1577a01c1586932dc7d03e6ff40abb72e. Share the world lifecycle between script and film providers for mixed playsets. 2 files from host.patch, 580 entries total.
Patch SHA-256 9a56e03142ca28503fa7baee2d5e45b5d13a6b2911874dd80606ef75fb6e14f2
Manifest SHA-256 b71756c8c1702af4c09469bc52765d52516f9d1b171b3c9781b900d387bde4cb

M-038 R16 follows dca8f5cc7f349df81d19c447cb4528f64722bac9. Move page text out of the example and allow opt-in planet sites alongside fleet words. 3 files from core.patch, 581 entries total.
Patch SHA-256 c6fc7df4e6ee4d9c4c957dd43adadb58f546e3c870a3bfab1c284a80669d01e6
Manifest SHA-256 a1ed751b935b518b9756bd9ecfa16db3110d05cfae81721c7efbebf4925a1d0a

M-032 R10 follows fc1dd5106edae4015255dca7737c4814fcab2fae. Keep a community site independent of the GalaxyInternet reader and backend. 9 files from ordinary.patch, 586 entries total.
Patch SHA-256 7580b394122ff0122ae5f13f8f73581c9a9b5951eb18f044c66bc5d14f9b0b56
Manifest SHA-256 bbebd1cfd3360166f90eb85e714d8096605952bfcbdeb17b849d2f3e846cea27

M-072 R2: Install extracted files and remove only receipted files. Base 9c127b230a7ff80015eb5d7452a7611346146fe7. Three Windows installer sources from installer.patch, preserving the compiled originals including their terminal line endings. No payload or test harness. 589 manifest entries.
Input SHA-256 8415414a0ee7c7c4f49c9a6235bef8d15db0797ab8191cf559e8e05285c1a117
Manifest SHA-256 a6b736d524b19bf41c4294d83857a7c848b56276b828f8d9fcf4bd56a05f8e1b

M-038 R17: Resolve declared capabilities and plugin words at runtime, separate the native provider. Base f08674cb929868ea1fa6eea87ad8a883789fa444. Public core and declaration changes from core.patch. Build with core/core.cmd and nlohmann/json. Native provider, binary payloads and Demo data excluded. 596 manifest entries.
Input SHA-256 12de077f049aac8a493522200eda3955866c29742f692e0bf4d77a91555e50e3
Manifest SHA-256 2ad8162a1bb81cd1c1126ef7eb4738bdfa06b9db85699c2f37ea4bd999654a20

M-038 R17: Load requested providers without presentation-specific branches and separate the platform package. Base f6b53f3a55a5091980f51232ea206532f25bc7bc. From R17 core.patch. Independent and default builds use runtime declarations. Verified the same core while adding Hello and removing music on a single isolated launch. No private provider code or runtime packages included. 596 manifest entries.
Input SHA-256 aca8db0151ef57688b265d2f5c376147520c38dd3a485ed2e7b9513a3ebefe13
Manifest SHA-256 87454b7ec15d453a5165f98fd29c24f7ead458f2e0a4f64b366f5b89262f5653

M-073 R1: Generate a deterministic standalone Stellaris line mod with Windows CNG. Base 39b0fe05b8581c857178e9c8cc16ae36fdbb2b31. Independent tool and player instructions from M-073 R1 line.patch. 599 manifest entries.
Input SHA-256 5921b1e835448f5386ea358ee2f8dff4b3f5c2fe718f682b3d98771957fbfb7b
Manifest SHA-256 da250bbd574add62591dc2c93cc7ffaf22aa1da2489def91ceb0e0d3610dfe46

M-038 R18: Mount and publish the runtime simulation anchor after Mod discovery. Base 3cd950e7091c89a5615f49498beed8d0337e9506. M-038 R18 core.patch on 39b0fe0, regenerate manifest after M-073; public runtime only. 600 manifest entries.
Input SHA-256 d3eb8f0f3692898100e8d5d14b4cd6d1cbe31d3962703bc108c6f9eb17e4a72d
Manifest SHA-256 3dda58f583d8f1d81485f881110869c94afdc42718762f0b94c61c10666b6fc1

M-038 R20: Name the media target check for its actual local audience. Base d6b72e5d3767b73ad6e11439482b90855379c877. R20 core.patch only. Native provider and helm builds stay separate. 600 manifest entries.
Input SHA-256 d4e26f4db026539fc3a8de862a546aff95bbbcd5999d83d0edbdab57193f12cd
Manifest SHA-256 44569af6a194f5c4e95f7933220b9b4e8018351f211363131633a148afce92c3

M-074 R1: Enable native multiplayer entry points for GalaxyInternet and both movie projects. Base 56a3f84d1a2cd00724b1202726aa6869a0f03c94. M-074 product.patch and the two movie projects from the author kit, including movie-author.patch 5cf18d58859a7cbbcd56377f51fbfecde9a9c803b49f028737f9524e6a2cd7fe. For an author build, stage tools/movie_project.py as author/movie/src/tools/movie_project.py, then run python build.py crossing and python build.py transit from author/movie. The two install packages retain their mis/requires.txt camera declaration. 607 manifest entries.
Input SHA-256 956a195f2d855bf0b260f25af2ee2a20838046cd221ec2bfdae240d9cb27ff95
Manifest SHA-256 008b022140238b17e3608f337206fed64d59165433aa627d0377361af0e9a412

M-075 R1: Open sample decisions and event entry points to multiplayer. Base c2e0a818b241957d1398bdcb74491654ed9354cc. M-075 product.patch, Keel generator with MIT header, Harbour and signals source overlays, plus separate Beacon and Meridian author scripts. Author patch 12e5966baa4c18684d3d1d62c5e7de7f11b60d04709380327e4a7f0e20a1252b. 614 manifest entries.
Input SHA-256 065a72cc6f3cddc5b1bcaf1423343764339e1ff38f56fdf35f4777a93a749a9d
Manifest SHA-256 eb6e895b8220100d6f6c4d53f0aba97359b6f060d4143fb93f0039fba2687bc0

M-038 R24 public changes on ddf35adfb0f86f544f8c35416a11cdbc87e2426f. Includes M-077 through M-080, M-038 R21 startup, M-082, M-084 R2 and R3, and M-085 R3. The packaged native provider and helm module are separate builds. 620 manifest entries.
Input SHA-256 87f1e36bc80af327a3c22bd71374844c0fa230cb6ad924997c962b25f86a65a2
Manifest SHA-256 34039d6e0197370cd65f7397e6b917a5371b50004d5cecd4d540d50ed3332850

M-088 R1 documents the packaged helm module and the public button example on M-038 R24. 620 manifest entries.
Input SHA-256 cebf3c2c30e9b842cd863a517ba86e0f268fd91fb68c5d601aa18b30ca2cc0c2
Manifest SHA-256 456e3675a8cf1a294f70b70ccfca94b33df05f4d9bf8d031084b2309c760f575

M-038 R25 helm controls and author notes from the R24 delta by M-085 R4, M-089 R1 and M-090 R1, retaining M-088 R1 on 6c0d21b. Four public files. Native implementation separate. Offline integration candidate. 620 manifest entries.
Input SHA-256 6d9d876e8f3faefd914399960c29806b19de6fb5c3dd6eb77e0a3ec645824a03
Manifest SHA-256 8f79c03d5b0694200977a6c7836859b6aba5052c10030e63530fcfe04deefa8c

M-038 R26 and M-090 R3 on 86e4e7e. Helm author notes for F8 takeover with overlapping windows. Single-player test of the packaged adapter. Native implementation separate. 620 manifest entries.
Input SHA-256 54cd928f809f45cf63ba1fe4cd3da741badf019375f29362e8a694a57bacd708
Manifest SHA-256 27b374f127aadfe45567606885dfca96a30d626fa18e35794685d1c35f0e9516

M-144 to M-149 R1 on 967ad00. R29 integration of package ownership, standalone movie exports, request ordering, media ownership, script dispatch and numbered ballots. Includes the corresponding R29 public dependencies and work from M-119, M-120 and M-126 R2. The native provider remains separate. 622 manifest entries.
Input SHA-256 bdbb337cb9504502002d48c7fb59d2e59c74c7e2a4b9f20f36037cb51613e231
Manifest SHA-256 6600bef8494055b4869bd0891d4040de4f9352733bcb441c63c9d8dc7c8bce44

M-160 to M-165 R1, R30 on b01bd60. Integrated registered script identity, independent camera queues, per-work installation, news facts and mailbox recovery. Updated Helm examples and synchronized shared author sources. The two game-specific providers and adaptation materials remain outside this source snapshot. 623 manifest entries.
Public input SHA-256 cefc5cefffc6b6e0ef82333516894081456346ae5452e3595749702f3f156a7d
Manifest SHA-256 3367260c266bdf1791a7125c578f91b65a184aad9cd0970d3671a156304977c8
