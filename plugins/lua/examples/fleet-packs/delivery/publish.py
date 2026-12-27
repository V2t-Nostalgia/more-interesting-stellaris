# SPDX-License-Identifier: MIT
"""Prepare a fresh trusted delivery from independently approved Lua packages."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import tempfile
from assemble import assemble

def build(register, base, publisher, packages, output):
    if publisher.name != "mis_lua.dll" or not packages:
        raise ValueError("expected the approved mis_lua.dll and at least one package")
    if any(output.resolve().is_relative_to(root.resolve()) for _, root in packages):
        raise ValueError("output inside package")
    image = publisher.read_bytes()
    if not image:
        raise ValueError("empty publisher")
    rows, folders, words = [], {}, {}
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        for i, (approved, root) in enumerate(packages):
            target = Path(temp) / f"{i}.json"
            assemble(register, base, approved, root, target)
            doc = json.loads(target.read_bytes())
            rule = doc.pop("script_delivery")
            inventory = doc.pop("mod_resources")
            if (set(rule) != {"folder","publisher","entry","scope","action","trigger","effect"}
                    or rule["publisher"] != publisher.name or rule["scope"] != "fleet"):
                raise ValueError(f"invalid approval for {root.name}")
            for key in ("folder","action","trigger","effect"):
                name = rule[key]
                if key != "folder" and not re.fullmatch(r"[a-z][a-z0-9_]{0,62}", name):
                    raise ValueError(f"invalid {key} for {root.name}")
                seen = folders if key == "folder" else words
                owner = seen.get(name.casefold())
                if owner:
                    raise ValueError(f"conflict {name}: {owner} / {root.name}.{key}")
                seen[name.casefold()] = f"{root.name}.{key}"
            rows.append(dict(script_delivery=rule, mod_resources=inventory))
    doc.update(script_packages=rows, publisher_sha256=hashlib.sha256(image).hexdigest())
    data = (json.dumps(doc, indent=2, ensure_ascii=False) + "\n").encode()
    if len(data) > 1 << 20:
        raise ValueError("profile too large")
    output.mkdir()
    plugins = output / "plugins"
    plugins.mkdir()
    for row in rows:
        folder = row["mod_resources"]["folder"]
        (plugins / f"mis_lua_{folder}.dll").write_bytes(image)
    profiles = output / "profiles"
    profiles.mkdir()
    (profiles / (doc["sha256"] + ".json")).write_bytes(data)

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    for key in ("register", "base", "publisher", "output"):
        p.add_argument(key, type=Path)
    p.add_argument("--pack", nargs=2, metavar=("APPROVED", "ROOT"), type=Path,
                   action="append", required=True, dest="packages")
    build(**vars(p.parse_args()))
