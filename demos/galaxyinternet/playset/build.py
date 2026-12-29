# SPDX-License-Identifier: MIT
"""Prepare an offline GalaxyInternet playset. Never import or run a site."""
import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import sys
import time
from tempfile import TemporaryDirectory
from zipfile import ZipFile

GI = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(GI / "directory"))
import assemble
import stat

def require(condition, message):
    if not condition:
        raise ValueError(message)

def checked(path, directory):
    info = path.lstat()
    require(not (getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT), path)
    require((stat.S_ISDIR if directory else stat.S_ISREG)(info.st_mode), path)

def files_in(folder):
    checked(folder, True)
    for path in folder.iterdir():
        if path.is_dir():
            yield from files_in(path)
        else:
            checked(path, False)
            yield path

LEGACY = ("northpost", "starletter", "tideport")
BASE = "galaxyinternet"
CONTROLS = "mis/controls.txt"


def digest(data):
    return sha256(data).hexdigest()


def read(path):
    checked(path, False)
    return path.read_bytes()


def encoded(doc):
    return (json.dumps(doc, ensure_ascii=False, indent=2) + "\n").encode()


def merge(owner, raw, names, routes):
    """Mirror posttext/merge_controls.hpp, keeping per-owner channel order."""
    require(0 < len(raw) <= 4096, f"{owner}: bad controls size")
    channels = []
    for line in raw.removesuffix(b"\n").split(b"\n"):
        key, _, channel = line.removesuffix(b"\r").decode("ascii").partition("=")
        require(re.fullmatch(r"[A-Za-z0-9_]{1,15}", key), f"{owner}: invalid control {key}")
        require(re.fullmatch(r"[a-z0-9_.-]{1,48}", channel), f"{owner}: invalid channel")
        require(key not in names, f"{owner}: duplicate control {key}")
        require(len(names) < 32, "too many controls")
        require(routes.setdefault(channel, owner) == owner, f"{owner}: disputed channel {channel}")
        names[key] = channel
        if channel not in channels:
            channels.append(channel)
    return channels


def archive(path, key):
    """Inventory a pack without unpacking its art or movie into another tree."""
    checked(path, False)
    files = {}
    with ZipFile(path) as z:
        seen = set()
        for item in z.infolist():
            name = item.filename
            require(name.casefold() not in seen, f"duplicate member {name}")
            seen.add(name.casefold())
            if name == key + ".mod":
                continue
            rel = name.removeprefix(key + "/")
            require(rel != name and all(p not in ("", ".", "..") for p in rel.split("/"))
                    and "\\" not in rel and ":" not in rel, name)
            require(0 < item.file_size <= 16 << 20 and len(files) < 4096, name)
            files[rel] = digest(z.read(item))
        desc = z.read(key + "/descriptor.mod")
        outer = z.read(key + ".mod")
        controls = z.read(key + "/" + CONTROLS) if CONTROLS in files else None
    return dict(format=1, folder=key, files=dict(sorted(files.items()))), desc, outer, controls


def source(root, key, archive_path=None):
    # Check loose inputs against the existing author archive before packaging.
    folder = root / key
    if archive_path is None:
        # verify.py compares a loose installation with the pinned plan.
        files = {}
        for path in files_in(folder):
            require(0 < path.stat().st_size <= 16 << 20 and len(files) < 4096, path)
            files[path.relative_to(folder).as_posix()] = digest(read(path))
        spec = dict(format=1, folder=key, files=files)
        return (spec, read(folder / "descriptor.mod"), read(root / (key + ".mod")),
                read(folder / CONTROLS) if CONTROLS in files else None)
    info = archive(archive_path, key)
    spec, _, outer, _ = info
    paths = {p.relative_to(folder).as_posix(): p for p in files_in(folder)}
    require(paths.keys() == spec["files"].keys(), key)
    for name, path in paths.items():
        require(path.stat().st_size <= 16 << 20 and digest(read(path)) == spec["files"][name], name)
    require(outer == read(root / (key + ".mod")), key)
    return info


def build(base, out, selected, media=False):
    base, out = base.resolve(), out.absolute()
    require(not out.exists(), "choose a new output directory")
    template = base / ("base-media.zip" if media else "galaxyinternet.zip")
    checked(template, False)
    assemble.templates(template)
    fixed = [BASE]
    sites, declarations, peers = {}, {}, {BASE: base / "responder.py"}

    def relative(path):
        return Path(os.path.relpath(path, out)).as_posix()

    for item in selected:
        if item in LEGACY:
            fixed.append(item)
            if item == "tideport":
                peers[item] = base / ("station.py" if media else "tideport.py")
            continue
        if item == "orchard":
            folder = GI / "directory/example/orchard"
        else:
            work = Path(item).resolve()
            checked(work / "mod", True)
            descriptors = list((work / "mod").glob("*.mod"))
            require(len(descriptors) == 1, f"{work}: expected one site")
            checked(descriptors[0], False)
            folder = descriptors[0].with_suffix("")
            for _ in files_in(folder):  # Reject non-regular files before packaging.
                pass
            if (work / "responder.py").exists():
                peers[folder.name] = work / "responder.py"
        key, listing = assemble.read_site(folder)
        require(key not in declarations and (key != "orchard" or item == key), key)
        require(not out.resolve().is_relative_to(folder.resolve()), "output inside site")
        declarations[key] = dict(**listing, page=len(sites) + 2,
                                 declaration=relative(folder / "site.json"),
                                 declaration_sha256=digest(read(folder / "site.json")))
        sites[key] = folder
    order = fixed + list(declarations) + (["giindex"] if sites else [])
    require(len(set(order)) == len(order) <= 32, "duplicate or too many packages")
    out.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=out.parent) as temp:
        stage = Path(temp) / "result"
        packs = stage / "packages"
        assemble.build(template, packs, list(sites.values()))
        specs, inputs, programs = [], [], []
        names, routes = {}, {}

        for key in order:
            if media and key in fixed + ["orchard"]:
                root = base / "mod"
                info = source(root, key, template if key == BASE else packs / "orchard.zip")
                if key == "orchard":
                    (packs / "orchard.zip").unlink()
                origin = {"mod_root": relative(root)}
            else:
                location = base if key in fixed else packs
                package = location / (key + ".zip")
                info = archive(package, key)
                origin = {"zip": relative(package) if location == base else "packages/" + package.name}
            spec, desc, outer, raw = info
            expected = desc.decode("utf8").rstrip() + f'\npath="mod/{key}"\n'
            require(outer.decode("utf8").replace("\r\n", "\n") == expected, f"{key}: descriptor mismatch")
            if key == BASE:
                for prefix in ("mis/event_media/", "mis/event_videos/"):
                    require(any(n.startswith(prefix) for n in spec["files"]) == media,
                            "unexpected base type")
            if key in declarations:
                require(not any(n.startswith("common/inline_scripts/gi/") for n in spec["files"]),
                        f"{key}: site must not override directory")
                require(f"events/{key}.txt" in spec["files"], f"{key}: missing event source")
                event = read(sites[key] / f"events/{key}.txt").decode("utf-8-sig")
                entry = re.escape(declarations[key]["entry"])
                require(re.search(rf"(?m)^\s*id\s*=\s*{entry}\s*$", event), f"{key}: missing entry")
                require(f"inline_script = gi/return_{key}" in event, f"{key}: missing return")
            require((raw is not None) == (key in peers), f"{key}: pair controls with one responder.py")
            if raw is not None:
                require(spec["files"][CONTROLS] == digest(raw), "controls changed")
                channels = merge(key, raw, names, routes)
                if key in declarations:
                    refresh = re.findall(r'mis_refresh_text\s*=\s*\{\s*channel\s*=\s*"([^"]+)"', event)
                    require(set(refresh) == set(channels), f"{key}: check refresh channels")
                program = read(peers[key])
                require(program, f"{key}: empty responder")
                programs.append(dict(owner=key, channels=channels, approved=False,
                                     script=relative(peers[key]), sha256=digest(program),
                                     args=["{mailbox}", "--until-eof"]))
            inputs.append(dict(folder=key, **origin, descriptor_sha256=digest(outer),
                               controls_sha256=spec["files"].get(CONTROLS),
                               site=declarations.get(key)))
            specs.append(spec)
        controls = "".join(f"{k}={v}\n" for k, v in names.items()).encode()
        require(len(controls) <= 4096, "merged controls too large")
        resources = dict(mod_resources=specs[0], local_sites=[dict(mod_resources=s) for s in specs[1:]])
        enabled = dict(enabled_mods=[f"mod/{k}.mod" for k in order], disabled_dlcs=[])
        (stage / "controls.txt").write_bytes(controls)
        (stage / "resources.json").write_bytes(encoded(resources))
        (stage / "dlc_load.json").write_bytes(json.dumps(enabled).encode())
        (stage / "sources.json").write_bytes(encoded(inputs))
        hashes = {f.name: digest(f.read_bytes()) for f in sorted(stage.iterdir()) if f.is_file()}
        review = dict(format=1, base="media" if media else "static", order=order,
                      inputs=hashes, programs=programs)
        (stage / "review.json").write_bytes(encoded(review))
        # A Windows scanner can briefly hold a newly created package open.
        for attempt in range(11):
            try:
                stage.rename(out)
                break
            except PermissionError:
                if attempt == 10 or out.exists():
                    raise
                time.sleep(.05)
    return review


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    mode = cli.add_mutually_exclusive_group(required=True)
    mode.add_argument("--static", type=Path)
    mode.add_argument("--media", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("sites", nargs="*")
    args = cli.parse_args()
    plan = build(args.static or args.media, args.out, args.sites, args.media is not None)
    print(plan["base"], *plan["order"])
    print("SHA-256", digest(read(args.out / "review.json")))
    print("Review required. No program started:", args.out / "review.json")
