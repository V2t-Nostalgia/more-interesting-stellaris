# SPDX-License-Identifier: MIT
"""Stage one registered example into a new, empty test layout."""
import argparse
import json
from pathlib import Path
import shutil

def stage(name, output):
    source = Path(__file__).resolve().parent
    pack = source / "examples" / name
    user = output / "userdir"
    dest = user / "mod" / name
    plugins = output / "mis" / "plugins"
    output.mkdir(parents=True, exist_ok=False)
    shutil.copytree(pack, dest)
    plugins.mkdir(parents=True)
    shutil.copyfile(source / "mis/plugins/mis_lua.dll", plugins / "mis_lua.dll")
    if not (dest / "mis/main.lua").is_file():
        raise FileNotFoundError(dest / "mis/main.lua")
    key = f"mod/{name}.mod"
    desc = (dest / "descriptor.mod").read_bytes()
    if not desc.endswith(b"\n"):
        raise ValueError("descriptor.mod must end with a newline")
    (user / key).write_bytes(desc + f'path="{dest.as_posix()}"\n'.encode("utf-8"))
    (user / "dlc_load.json").write_text(json.dumps({"enabled_mods": [key], "disabled_dlcs": []}), encoding="utf-8")
    print(f'Use this user directory in the isolated host: -userdir="{user}"')

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", choices=("convoy", "academy"))
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    stage(args.name, args.output.resolve())
