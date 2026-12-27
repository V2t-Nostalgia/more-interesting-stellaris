# SPDX-License-Identifier: MIT
"""Hide decorative reply art when other authors replace comments with source notes."""
import re
import sys
from zipfile import ZipFile, ZIP_DEFLATED


def reconcile(gui, local):
    labels = dict(re.findall(r'(?m)^[ \t]*(gir4_\w+):\d+ "([^"\n]*)"', local))
    lines = gui.splitlines(keepends=True)
    result = []
    for i, line in enumerate(lines):
        # The news adapter can redirect an existing control to another label.
        # Read the referenced text, not the old position or the control name.
        following = lines[i+1] if i+1 < len(lines) else ""
        if 'name = "gi_speaker' in line:
            key = re.search(r'text = "(gir4_r\d+reply[01])"', following)
            if key and not labels.get(key[1], "").lstrip().startswith("§L"):
                continue
        if re.search(r'spriteType = "GFX_gir4_(like|reply|share)"', line):
            key = re.search(r'text = "(gir4_p\d+(?:like|reply|share))"', following)
            if key and key[1] in labels and not labels[key[1]].strip():
                continue
        result.append(line)
    return "".join(result)


def finish(source, dest):
    path = "galaxyinternet/interface/gir4.gui"
    loc = "galaxyinternet/localisation/simp_chinese/gir4_l_simp_chinese.yml"
    with ZipFile(source) as z:
        gui = reconcile(z.read(path).decode(), z.read(loc).decode("utf-8-sig"))
        with ZipFile(dest, "x", ZIP_DEFLATED) as out:
            for k in z.namelist():
                out.writestr(k, gui.encode() if k == path else z.read(k))


if __name__ == "__main__":
    finish(*sys.argv[1:])
