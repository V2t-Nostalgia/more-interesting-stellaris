# SPDX-License-Identifier: MIT
"""Build this demonstration only. No launcher, runtime or registration changes."""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys

SITE = Path(__file__).resolve().parents[1]


def run(script, *args):
    subprocess.run([sys.executable, "-B", str(script), *map(str, args)], check=True)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def native_layout(data):
    # Preserve the reviewed native template's indented separator after Git export.
    return data.replace(b'\n\n\n        iconType = { name = "gir4_img0"',
                        b'\n\n        \n        iconType = { name = "gir4_img0"')


def film_slot(still, target, assets):
    """Recreate the film template. stream.py restores the local still before use."""
    prefix = "galaxyinternet/"
    with ZipFile(still) as src:
        files = {k: src.read(k) for k in src.namelist()}
    gui = prefix + "interface/gir4.gui"
    gfx = prefix + "interface/gir4.gfx"
    pages = native_layout(files[gui]).split(b"    containerWindowType = {")
    count = 0
    for i, page in enumerate(pages):
        if not any(tag in page for tag in (b'name = "gir4_p0body"', b'name = "gir4_p10body"')):
            continue
        pages[i], n = re.subn(rb'name = "gir4_img[0-9]+" spriteType = "GFX_gir4_earth"',
                              b'name = "mis_film" spriteType = "GFX_gir4_postfilm"', page)
        if n != 1:
            raise ValueError("expected one departure photo per native window")
        count += n
    if not count or b"GFX_gir4_postfilm" in files[gfx] or not files[gfx].rstrip().endswith(b"}"):
        raise ValueError("expected still-image template")
    files[gui] = b"    containerWindowType = {".join(pages)
    sprite = b'    spriteType = { name = "GFX_gir4_postfilm" textureFile = "gfx/gir4/post.dds" }\n'
    files[gfx] = files[gfx].rsplit(b"}", 1)[0] + sprite + b"}\n"
    files[prefix + "mis/event_media/post.txt"] = b'GFX_gir4_postfilm = "mis/event_videos/post.mjf"\n'
    for folder, name in (("gfx/gir4/", "post.dds"), ("mis/event_videos/", "post.mjf")):
        files[prefix + folder + name] = (assets / name).read_bytes()
    with ZipFile(target, "x", ZIP_DEFLATED) as dest:
        for k, v in files.items():
            dest.writestr(k, v)


def build(output, assets, font):
    if not __debug__:
        raise ValueError("build with assertions enabled")
    if output.exists():
        raise FileExistsError(output)
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as tmp, TemporaryDirectory(dir=output.parent) as pending:
        work = Path(tmp)
        stage = Path(pending)
        user = stage / "userdir"
        mods = user / "mod"
        mods.mkdir(parents=True)
        skin = work / "skin"
        skin.mkdir()
        shutil.copyfile(SITE / "firmament/skin.py", skin / "skin.py")
        inputs = {"font": digest(font)}
        for name in ("post.dds", "post.mjf"):
            inputs[name] = digest(assets / name)
        for folder, pattern in (("scenes", "*.jpg"), ("portraits", "*.png")):
            (skin / folder).mkdir()
            for file in sorted((assets / folder).glob(pattern)):
                inputs[file.relative_to(assets).as_posix()] = digest(file)
                shutil.copyfile(file, skin / folder / file.name)
        base = work / "base"
        run(SITE / "base/pack.py", base)
        for key in ("northpost", "starletter", "tideport"):
            with ZipFile(base / (key + ".zip")) as z:
                z.extractall(mods)
            if key in ("northpost", "starletter"):
                page = mods / key / "interface" / (key + ".gui")
                page.write_bytes(native_layout(page.read_bytes()))
        orchard = SITE / "directory/example"
        shutil.copyfile(orchard / "orchard.mod", mods / "orchard.mod")
        shutil.copytree(orchard / "orchard", mods / "orchard", ignore=shutil.ignore_patterns("site.json"))
        shutil.copyfile(base / "tideport.py", user / "station.py")
        film = work / "film.zip"
        film_slot(base / "galaxyinternet.zip", film, assets)
        followed = work / "followed.zip"
        stream = work / "stream.zip"
        frame = work / "frame.zip"
        themed = work / "themed.zip"
        run(SITE / "follow/follow.py", film, followed)
        run(SITE / "follow/check.py", film, followed)
        run(SITE / "follow/stream.py", followed, stream)
        run(SITE / "firmament/media.py", stream, frame, assets / "post.mjf", assets / "post.dds")
        run(skin / "skin.py", frame, themed, font)
        news = work / "news"
        run(SITE / "playset/news_feed.py", themed, base / "responder.py", news)
        bundle = user / "base-media.zip"
        (news / bundle.name).rename(bundle)
        (news / "responder.py").rename(user / "responder.py")
        shutil.copyfile(SITE / "news/service.py", user / "service.py")
        run(SITE / "follow/check_stream.py", bundle)
        with ZipFile(bundle) as z:
            z.extractall(mods)
        run(SITE / "playset/build.py", "--media", user, stage / "plan", "northpost", "starletter",
            "tideport", SITE / "lantern", SITE / "guests/aurora", SITE / "guests/beacon", "orchard")
        bundle.unlink()
        (stage / "assets.json").write_bytes(json.dumps(inputs, sort_keys=True, indent=2).encode())
        stage.rename(output)
    print("Review before use:", output / "plan/review.json")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    cli.add_argument("--assets", type=Path, required=True)
    cli.add_argument("--font", type=Path, required=True)
    args = cli.parse_args()
    build(args.output.absolute(), args.assets.resolve(), args.font.resolve())
