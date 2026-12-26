<!-- SPDX-License-Identifier: MIT -->
# Source snapshots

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
