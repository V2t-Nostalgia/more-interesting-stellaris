# SPDX-License-Identifier: MIT
"""Compare an unchanged reviewed plan with source bytes or an installed mod/."""
import argparse
import json
from pathlib import Path

import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build import archive, digest, merge, read, require, source


def verify(root, expected, installed=None):
    raw = read(root / "review.json")
    require(digest(raw) == expected, "review changed")
    plan = json.loads(raw)
    for name in ("controls.txt", "sources.json", "resources.json", "dlc_load.json"):
        require(digest(read(root / name)) == plan["inputs"][name], name)
    sources = json.loads(read(root / "sources.json"))
    resources = json.loads(read(root / "resources.json"))
    order = plan["order"]
    specs = [resources["mod_resources"]] + [s["mod_resources"] for s in resources["local_sites"]]
    require(order == [s["folder"] for s in sources] == [s["folder"] for s in specs], "order")
    enabled = dict(enabled_mods=[f"mod/{n}.mod" for n in order], disabled_dlcs=[])
    require(read(root / "dlc_load.json") == json.dumps(enabled).encode(), "enabled mods")
    names, routes, channels = {}, {}, {}
    for item, spec in zip(sources, specs):
        key = item["folder"]
        if item["site"]:
            site = item["site"]
            require(digest(read(root / site["declaration"])) == site["declaration_sha256"], key)
        if installed:
            actual = source(installed, key)
        elif "zip" in item:
            actual = archive(root / item["zip"], key)
        else:
            actual = source(root / item["mod_root"], key)
        found, _, outer, controls = actual
        require(found == spec and digest(outer) == item["descriptor_sha256"], key)
        if controls is not None:
            require(digest(controls) == item["controls_sha256"], key)
            channels[key] = merge(key, controls, names, routes)
    merged = "".join(f"{k}={v}\n" for k, v in names.items()).encode()
    require(read(root / "controls.txt") == merged, "controls")
    for peer in plan["programs"]:
        owner = peer["owner"]
        require(peer["approved"] is False and channels.pop(owner, None) == peer["channels"], owner)
        require(digest(read(root / peer["script"])) == peer["sha256"], owner)
    require(not channels, "missing program")
    return order


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root", type=Path)
    cli.add_argument("expected", help="SHA-256 of review.json retained separately during review")
    cli.add_argument("--installed", type=Path, help="check the selected folders in this mod/ instead")
    args = cli.parse_args()
    print("Verified bytes only:", *verify(args.root, args.expected, args.installed))
