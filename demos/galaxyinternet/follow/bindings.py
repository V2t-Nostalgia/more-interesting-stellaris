# SPDX-License-Identifier: MIT
"""Check the native follow windows in an assembled GalaxyInternet media ZIP."""
import json
import re
import sys
from zipfile import ZipFile


def require(ok, message):
    if not ok:
        raise ValueError(message)


def check(z):
    """Read an already composed ZIP. No extraction or game-side registration."""
    root = "galaxyinternet/"
    require(len(set(z.namelist())) == len(z.namelist()), "duplicate entry")

    def text(name):
        return z.read(root + name).decode("utf-8-sig").replace("\r\n", "\n")

    gui = text("interface/gir4.gui")
    events = text("events/gir4.txt")
    controls = {}
    for line in text("mis/controls.txt").splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        key, channel = map(str.strip, line.split("=", 1))
        require(key not in controls, key)
        controls[key] = channel
    media = text("mis/event_media/post.txt")
    sprite = "GFX_gir4_postfilm"
    require(re.fullmatch(r'\s*GFX_gir4_postfilm\s*=\s*"mis/event_videos/post\.mjf"\s*', media),
            "unexpected post source")
    require(z.getinfo(root + "mis/event_videos/post.mjf").file_size > 16, "missing post")
    windows = {}
    for block in re.split(r"^    containerWindowType = \{\n", gui, flags=re.M)[1:]:
        name = block.split('"')[1]
        require(name not in windows, name)
        windows[name] = block
    p, s, rp, rs = "gir4_p0body", "gir4_p1body", "gir4_r0post", "gir4_r1post"
    for key, channel in ((p, "lin.departure"), (s, "shen.watch"),
                         (rp, "lin.departure"), (rs, "shen.watch")):
        require(controls.get(key) == channel, "wrong channel for " + key)
    matrix = {1: ([p, s], True), 8500: ([], False), 8501: ([p], True),
              8502: ([s], False), 8503: ([p, s], True),
              8504: ([rp], False), 8505: ([rs], False)}
    result = {}
    for event, (expected, film) in matrix.items():
        blocks = re.findall(r"^country_event = \{\n    id = gir4\." + str(event)
                            + r"\n(.*?)^\}", events, re.M | re.S)
        require(len(blocks) == 1, str(event))
        key = re.search(r'custom_gui = "([^"]+)"', blocks[0])[1]
        page = windows[key]
        names = re.findall(r'\bname\s*=\s*"([^"]+)"', page)
        found = [k for k in names if k in controls]
        require(sorted(found) == sorted(expected), "unexpected text in " + key)
        for name in expected:
            require(re.search(r'instantTextBoxType\s*=\s*\{\s*name\s*=\s*"'+name+'"', page),
                    "not a text box in " + key)
        require(names.count("mis_film") == int(film) == page.count('"'+sprite+'"'),
                "unexpected media in " + key)
        if film:
            require(re.search(r'iconType\s*=\s*\{\s*name\s*=\s*"mis_film"\s+'
                              r'spriteType\s*=\s*"GFX_gir4_postfilm"', page), key)
        for line in blocks[0].splitlines():
            if "option =" in line and "name = gir4_reload " not in line:
                require("refresh_" not in line and "mis_refresh_text" not in line,
                        "navigation must not request text in " + key)
        result["gir4."+str(event)] = dict(window=key, controls={k:controls[k] for k in found},
                                          media=sprite if film else None)
    return result


if __name__ == "__main__":
    with ZipFile(sys.argv[1]) as package:
        print(json.dumps(check(package), indent=2))
