# SPDX-License-Identifier: MIT
"""Materialize only the reviewed playset into a trusted installation sink."""
import json
from pathlib import Path
from zipfile import ZipFile
from verify import verify
from build import read, digest, require


def assemble_review(root, expected, profile, approved, emit):
    """Use a separately trusted profile and owner->digest approvals.
    emit(relative_name, bytes) must stage privately until this call succeeds.
    No launch, discovery, registration of executables or in-place Mod changes.
    """
    root = Path(root)
    order = verify(root, expected)
    raw = read(root / "review.json")
    require(digest(raw) == expected, "review changed")
    plan = json.loads(raw)

    def item(name):
        data = read(root / name)
        require(digest(data) == plan["inputs"][name], name)
        return data

    sources = json.loads(item("sources.json"))
    resources = json.loads(item("resources.json"))
    require(set(resources) == {"mod_resources", "local_sites"}, "resource fields")
    rows = [resources["mod_resources"]] + [s["mod_resources"] for s in resources["local_sites"]]
    require(order == [r["folder"] for r in rows] == [r["folder"] for r in sources], "folders")
    peers = {}
    for entry in plan["programs"]:
        owner = entry["owner"]
        require(owner in order and owner not in peers and
                approved.get(owner) == entry["sha256"] and
                entry["args"] == ["{mailbox}", "--until-eof"], "unapproved peer")
        data = read(root / entry["script"])
        require(digest(data) == approved[owner], owner)
        peers[owner] = data
    for src, row in zip(sources, rows):
        name = src["folder"]
        files = {name + "/" + k: v for k, v in row["files"].items()}
        files[name + ".mod"] = src["descriptor_sha256"]
        archive = ZipFile(root / src["zip"]) if "zip" in src else None
        try:
            for rel, pin in files.items():
                data = archive.read(rel) if archive else read(root / src["mod_root"] / rel)
                require(digest(data) == pin, rel)
                emit("mod/" + rel, data)
        finally:
            if archive:
                archive.close()
    return dict(profile, **resources), item("dlc_load.json"), peers
