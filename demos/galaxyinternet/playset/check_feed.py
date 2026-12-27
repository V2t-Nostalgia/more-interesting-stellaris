# SPDX-License-Identifier: MIT
"""Check the installed media feed and routes against a previously reviewed plan."""
import argparse
import json
import sys
from pathlib import Path
from types import SimpleNamespace

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here), str(here.parent / "follow")]
from verify import verify
from build import digest, read, require
from bindings import check


class InstalledFeed:
    """Read the four text files requested by bindings.check without repacking video."""

    def __init__(self, folder, files):
        self.folder = folder
        self.files = {"galaxyinternet/" + name: value for name, value in files.items()}

    def namelist(self):
        return list(self.files)

    def read(self, name):
        expected = self.files[name]
        content = read(self.folder / name)
        require(digest(content) == expected, name)
        return content

    def getinfo(self, name):
        require(name in self.files, name)
        return SimpleNamespace(file_size=(self.folder / name).stat().st_size)


def check_feed(plan, pin, userdir):
    installed = userdir / "mod"
    order = verify(plan, pin, installed)
    require(order[0] == "galaxyinternet", "missing main site")
    require(read(userdir / "dlc_load.json") == read(plan / "dlc_load.json"), "enabled mods")
    resources = json.loads(read(plan / "resources.json"))
    pages = check(InstalledFeed(installed, resources["mod_resources"]["files"]))
    routes = dict(line.split("=", 1) for line in read(plan / "controls.txt").decode().splitlines())
    for page in pages.values():
        for name, channel in page["controls"].items():
            require(routes.get(name) == channel, name)
    return pages


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("plan", type=Path)
    cli.add_argument("pin", help="SHA-256 retained independently at review")
    cli.add_argument("userdir", type=Path)
    args = cli.parse_args()
    print(json.dumps(check_feed(args.plan, args.pin, args.userdir), indent=2))
