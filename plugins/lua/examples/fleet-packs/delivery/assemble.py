# SPDX-License-Identifier: MIT
"""Register the fleet owner and optional reviewed content independently."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ENTRY = "mis/main.lua"

def assemble(register, base, rule, mod, out, content=()):
    spec = json.loads(rule.read_bytes())
    roots = [mod, *content]
    if (spec["folder"] != mod.name or spec.get("entry", ENTRY) != ENTRY
            or len({p.name.casefold() for p in roots}) != len(roots)
            or any(out.resolve().is_relative_to(p.resolve()) for p in roots)):
        raise ValueError("declaration and resource root mismatch")
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        def reviewed(root):
            target = Path(temp) / "profile.json"
            subprocess.run([sys.executable, "-B", register, base, root, target], check=True)
            return json.loads(target.read_bytes())

        profile = reviewed(mod)
        extra = [reviewed(p)["mod_resources"] for p in content]
        for index, row in enumerate([profile["mod_resources"], *extra]):
            matches = [k for k in row["files"] if k.casefold() == ENTRY]
            if matches != ([ENTRY] if index == 0 else []):
                raise ValueError("missing or conflicting fleet entry")
        if extra:
            profile["content_resources"] = extra
        else:
            profile.pop("content_resources", None)
        profile["script_delivery"] = spec
        data = (json.dumps(profile, indent=2, ensure_ascii=False) + "\n").encode()
        if len(data) > 1 << 20:
            raise ValueError("profile too large")
        with out.open("xb") as f:
            f.write(data)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("register", "base", "rule", "mod", "out"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--content", action="append", type=Path, default=[])
    assemble(**vars(parser.parse_args()))
