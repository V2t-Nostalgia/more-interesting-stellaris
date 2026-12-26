<!-- SPDX-License-Identifier: MIT -->
# Reviewed resources for one unpacked Mod

An assembler can use one trusted profile to admit a reviewed set of content
before startup. Keep the profile and tools outside the Mod. Review the source
tree before registering it. Checksums detect drift from this decision. They
do not establish who supplied a Mod. Keep the package and trusted profile
read-only during startup and while the game is running.

Use Python 3.9+ on the assembly machine. For example, from the repository root:

~~~text
python -B tools/register_mod.py base.json staging/mod/sample output/profile.json
python -B tools/test_register_mod.py
~~~

Use the already approved executable profile as the first argument. The output
directory must exist. The tool replaces only the output file, atomically after
scanning. Deploy the result as the corresponding executable profile through
the host's normal trusted provisioning path. Keep plugin approvals separate.
Re-register and restart after each edit. The runtime does not use Python.

The tool replaces the top-level mod_resources member with format 1, the
single folder name, and files, a map of Mod-relative forward-slash names to
lowercase SHA-256. The folder is a portable ASCII identifier of 1 to 128
letters, digits, hyphens or underscores. Windows device names are excluded.
Include descriptor.mod. Limits are 4096 nonempty files, 16 MiB each and
1 MiB for the resulting profile. Links and reparse points in the tree are
rejected. The assembler must also constrain the staging parent and ensure
the chosen Mod matches the enabled descriptor and effective mount.

After normal executable verification, pass the trusted profile and Mod parent
to files::verify_mod in core/files/inventory.h. Supply a non-following type
check for files and directories, and a file digest verifier. On failure,
stop before admitting plugins. On success keep the returned root and digest
map on the owner thread. For a mounted Reader check origin and links on open.
Set accept to verify the exact byte span by virtual path and registered digest
before snapshot publication. An unknown path or mismatched byte span must
return false. Consumers share the same read-only files group. The delivery
selects the union of approved directories for its plugins and captures once
per view. Each consumer still validates its own format. Existing snapshot
limits and virtual path rules apply. This facility grants no additional
plugin permissions, provides no runtime writes and assumes one unpacked Mod.

## Share one view between text and video

When a plugin needs an individual file alongside the directories captured
for another plugin, set the internal Reader.required span to the exact
virtual paths. The host owns the span and the strings for the lifetime of
the reader. Deduplicate the requested paths before capture. Include at
least one directory in the capture call.

For example, a host can supply mis/controls.txt for the text plugin at
registration, then include that same reviewed path in Reader.required
when capturing mis/event_media and mis/event_videos after mounting.
This avoids listing the entire mis directory. The same acceptance check
applies to each required file. If joint capture fails, the film provider
does not signal world readiness with an incomplete view.

Both plugins can use one event window. A text update changes the existing
control without reopening the media slot. On navigation, release the old
slot before the original action. Each new window resolves its own controls
and picture. This requires a host with both providers connected.
