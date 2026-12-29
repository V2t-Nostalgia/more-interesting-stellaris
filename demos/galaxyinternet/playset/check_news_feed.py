# SPDX-License-Identifier: MIT
"""Validate reachable controls *after* agency placement and social assembly."""
import argparse
import json
import re
from pathlib import Path

from verify import verify
from build import read, require


def check(plan, pin, mod):
    verify(plan, pin, mod)
    base = json.loads(read(plan / "review.json"))["base"]
    require(base in ("media", "static"), base)
    root = mod / "galaxyinternet"
    controls = dict(line.split("=") for line in read(root / "mis/controls.txt").decode().splitlines())
    gui = read(root / "interface/gir4.gui").decode("utf-8-sig")
    events = read(root / "events/gir4.txt").decode("utf-8-sig")
    pages = {m[1]: m[2] for m in re.finditer(
        r'^    containerWindowType = \{\s+name = "([^"]+)"(.*?)^    \}', gui, re.M | re.S)}
    records = {int(m[1]): m[2] for m in re.finditer(
        r'^country_event = \{\s+id = gir4\.(\d+)\n(.*?)^\}', events, re.M | re.S)}

    def route(event, label):
        row, = [line for line in records[event].splitlines() if "name = " + label + " " in line]
        require("refresh_" not in row, row)
        return int(re.search(r'country_event = \{ id = gir4\.(\d+)', row)[1])

    def view(i):
        return pages[re.search(r'custom_gui = "([^"]+)"', records[i])[1]]

    def channel(i, key):
        require(view(i).count('name = "' + key + '"') == 1, (i, key))
        return controls[key]

    local = route(1, "gir4_tab2")
    reply = route(local, "gir4_p8read")
    news = route(1, "gir4_news")
    for i, key in ((local, "gir4_p4body"), (reply, "gir4_r4post"), (news, "gir4_newstext")):
        require(channel(i, key) == "news.contact", key)
    for i in range(3):
        require(channel(1, f"gir4_heat{i}") == f"local.hot{i}", i)
    for i, keys in ((1, [0, 1]), (8501, [0]), (8502, [1]), (8503, [0, 1])):
        for k, name in enumerate(("lin.departure", "shen.watch")):
            key = f"gir4_p{k}body"
            if k in keys:
                require(channel(i, key) == name, (i, key))
            else:
                require('name = "' + key + '"' not in view(i), (i, key))
        require(view(i).count('name = "mis_film"') == int(base == "media" and 0 in keys), i)
    for i in (local, reply, news, 8504, 8505):
        require('name = "mis_film"' not in view(i), i)
    return dict(local=local, quote=reply, news=news, next_post=route(1, "gi7_down"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("plan", type=Path)
    parser.add_argument("pin")
    parser.add_argument("mod", type=Path)
    print(json.dumps(check(**vars(parser.parse_args()))))
