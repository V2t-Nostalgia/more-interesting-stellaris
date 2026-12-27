# SPDX-License-Identifier: MIT
"""Build the still-image site, its two neighbours and a separate guest site."""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
SITES = HERE.parent


def bundle(root, name, out):
    folder = root / name
    with ZipFile(out / (name + ".zip"), "x", ZIP_DEFLATED) as z:
        for p in [root / (name + ".mod"), *sorted(folder.rglob("*"))]:
            if p.is_file():
                if p.suffix not in {".mod", ".gui", ".gfx", ".dds", ".txt", ".yml"}:
                    raise ValueError(p)
                z.write(p, p.relative_to(root).as_posix())


def build(out):
    source = HERE / "mod"
    if out.resolve().is_relative_to(source):
        raise ValueError("choose an output outside mod/")
    out.mkdir(parents=True)
    shutil.copyfile(HERE.parents[2] / "LICENSES/MIT.txt", out / "MIT.txt")
    python = [sys.executable, "-B"]
    with TemporaryDirectory(dir=out) as temp:
        work = Path(temp) / "joint"
        subprocess.run([*python, SITES / "news/joint.py", source / "galaxyinternet",
                        HERE / "posts.py", work], check=True)
        (work / "site").rename(work / "galaxyinternet")
        shutil.copyfile(source / "galaxyinternet.mod", work / "galaxyinternet.mod")
        bundle(work, "galaxyinternet", out)
        shutil.copyfile(work / "responder.py", out / "responder.py")
    for name in ("northpost", "starletter"):
        bundle(source, name, out)
    guest = SITES / "tideport"
    subprocess.run([*python, guest / "pack.py", out / "tideport.zip"], check=True)
    shutil.copyfile(guest / "responder.py", out / "tideport.py")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    build(cli.parse_args().output)
