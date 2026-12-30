# SPDX-License-Identifier: MIT
"""Build a standalone reader or copy an independent content-only site."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

HERE = Path(__file__).resolve().parent
GI = HERE.parent


def write(output, files):
    with ZipFile(output, "x", ZIP_DEFLATED) as package:
        for name, data in sorted(files.items()):
            package.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED)


def content(root, output):
    """Optional distribution helper. A local author can copy this pair directly."""
    descriptor, = root.glob("*.mod")
    folder = descriptor.with_suffix("")
    if not folder.is_dir():
        raise ValueError("expected a sibling directory named after the descriptor")
    files = {}
    for path in [descriptor, *folder.rglob("*")]:
        if path.is_symlink():
            raise ValueError(path)
        if not path.is_file() or path == folder / "site.json":
            continue
        if path.suffix.lower() not in {".mod", ".gui", ".gfx", ".dds", ".txt", ".yml"}:
            raise ValueError("expected native site data: " + str(path))
        files["documents/mod/" + path.relative_to(root).as_posix()] = path.read_bytes()
    write(output, files)


def reader(assets, font, output):
    sys.path.insert(0, str(GI))
    from base.pack import bundle
    from news.joint import integrate
    from news import enable
    from voices.mount import resource
    from firmament.finish import finish

    def run(script, *args):
        subprocess.run([sys.executable, "-B", script, *args], check=True)

    with TemporaryDirectory(dir=output.parent) as tmp:
        work = Path(tmp)
        root = work / "mod"
        site = root / "galaxyinternet"
        origin = GI / "base/mod"
        shutil.copytree(origin / site.name, site)
        shutil.copyfile(origin / "galaxyinternet.mod", root / "galaxyinternet.mod")
        integrate(site, GI / "news")
        bundle(root, site.name, work)
        run(GI / "follow/follow.py", work / "galaxyinternet.zip", work / "followed.zip")
        run(GI / "follow/stream.py", work / "followed.zip", work / "stream.zip")
        for group in ("scenes", "portraits"):
            shutil.copytree(assets / group, work / group)
        shutil.copyfile(GI / "firmament/skin.py", work / "skin.py")
        run(work / "skin.py", work / "stream.zip", work / "styled.zip", font, "--still")
        edits = {
            "mis/controls.txt": (enable.feed, "utf8"),
            "interface/gir4.gui": (enable.local_agency, "utf8"),
            "localisation/simp_chinese/gir4_l_simp_chinese.yml": (enable.agency, "utf-8-sig"),
        }
        with ZipFile(work / "styled.zip") as src, ZipFile(work / "feed.zip", "x", ZIP_DEFLATED) as dst:
            for name in src.namelist():
                data = src.read(name)
                rel = name.removeprefix("galaxyinternet/")
                if rel in edits:
                    transform, encoding = edits.pop(rel)
                    data = transform(data.decode(encoding)).encode(encoding)
                dst.writestr(name, resource(name, data))
            dst.writestr("galaxyinternet/localisation/english/gir4_l_english.yml",
                         (GI / "voices/gir4_l_english.yml").read_bytes())
            if edits:
                raise ValueError(sorted(edits))
        finish(work / "feed.zip", work / "reader.zip")
        with ZipFile(work / "reader.zip") as archive:
            files = {"documents/mod/" + name: archive.read(name) for name in archive.namelist()}
        # Installer payload. Never interpreted as a Mod-provided command.
        files["game/mis/galaxyinternet/backend.py"] = (HERE / "backend.py").read_bytes()
        # The base package owns posttext.dll and its matching word declaration.
        write(output, files)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(required=True, dest="command")
    main = commands.add_parser("reader")
    main.add_argument("assets", type=Path)
    main.add_argument("font", type=Path)
    guest = commands.add_parser("content")
    guest.add_argument("root", type=Path)
    for sub in (main, guest):
        sub.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.command == "reader":
        reader(args.assets, args.font, args.output)
    else:
        content(args.root, args.output)
