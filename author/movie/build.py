# SPDX-License-Identifier: MIT
"""Build a standalone story Mod from a saved v1 project and its author's event."""
import argparse
import json
import sys
from pathlib import Path
from textwrap import indent
from zipfile import ZipFile, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from movie_project import load_project, sequence_export


def build(name, destination=ROOT / "out" / "movie"):
    base = HERE / "work" / name
    doc = load_project(base.with_suffix(".json"))
    scopes = json.loads(base.with_suffix(".scopes.json").read_bytes())
    result = sequence_export(doc["shots"], scopes)
    if result["errors"]:
        raise ValueError(result["errors"])
    template = base.with_suffix(".in").read_text(encoding="utf8")
    if template.count("@EFFECT@") != 1:
        raise ValueError("Expected one @EFFECT@ in the event")
    script = result["script"]
    event = template.replace("@EFFECT@", indent(script.rstrip(), "        "))
    destination.mkdir(parents=True, exist_ok=True)
    (destination / (name + ".txt")).write_text(script, encoding="utf-8", newline="\n")
    slug = "ms_" + name
    descriptor = f'name="Movie Stellaris - {name.title()}"\nsupported_version="4.6.*"\n'
    files = {
        f"mod/{slug}.mod": descriptor + f'path="mod/{slug}"\n',
        f"mod/{slug}/descriptor.mod": descriptor,
        f"mod/{slug}/mis/requires.txt": "camera\n",
        f"mod/{slug}/events/{slug}.txt": event,
        f"mod/{slug}/common/on_actions/{slug}.txt":
            f"on_game_start_country = {{ events = {{ {slug}.1 }} }}\n",
    }
    output = destination / name
    output.mkdir(parents=True, exist_ok=True)
    with ZipFile(output.with_suffix(".zip"), "w", ZIP_DEFLATED) as z:
        for key, value in files.items():
            file = output / key
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_bytes(value.encode())
            z.writestr(key, file.read_bytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("name", choices=["crossing", "transit"])
    parser.add_argument("--output", type=Path, default=ROOT / "out" / "movie")
    args = parser.parse_args()
    build(args.name, args.output)

