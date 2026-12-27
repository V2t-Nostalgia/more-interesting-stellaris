# SPDX-License-Identifier: MIT
"""Stage one copy of each example. Change only the enabled list between starts."""
import argparse
import json
import shutil
from pathlib import Path

def install(examples, user, names):
    keys = []
    for name in names:
        folder = user / "mod" / name
        shutil.copytree(examples / name, folder)
        desc = (folder / "descriptor.mod").read_bytes()
        if not desc.endswith(b"\n"):
            raise ValueError("descriptor.mod must end with a newline")
        key = f"mod/{name}.mod"
        (user / key).write_bytes(desc + f'path="{folder.as_posix()}"\n'.encode())
        keys.append(key)
    (user / "dlc_load.json").write_text(json.dumps(
        {"enabled_mods": keys, "disabled_dlcs": []}), encoding="utf-8")

def stage(name, output, hello=None):
    source = Path(__file__).resolve().parent
    output.mkdir(parents=True, exist_ok=False)
    plugins = output / "mis/plugins"
    plugins.mkdir(parents=True)
    files = ["mis_lua.dll"]
    names = [name]
    if hello:
        files.append("hello.dll")
        names.insert(0 if hello == "first" else 1, "hello")
    for dll in files:
        shutil.copyfile(source / "mis/plugins" / dll, plugins / dll)
    if not (source / "examples" / name / "mis/main.lua").is_file():
        raise FileNotFoundError("missing fleet entry")
    user = output / "userdir"
    install(source / "examples", user, names)
    print(f'Use this user directory in the isolated host: -userdir="{user}"')

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name", choices=("convoy", "academy"))
    parser.add_argument("output", type=Path)
    parser.add_argument("--hello", choices=("first", "last"))
    args = parser.parse_args()
    stage(args.name, args.output.resolve(), args.hello)
