# SPDX-License-Identifier: MIT
"""Bundle one unpacked station. Never write over an existing package."""
from pathlib import Path
import sys
from zipfile import ZipFile, ZIP_DEFLATED

from responder import CHANNEL, BULLETINS

ROOT = Path(__file__).resolve().parent / "mod"


def pack(output):
    if not BULLETINS:
        raise ValueError("expected at least one bulletin")
    for lines in BULLETINS:
        if len(lines) != 2 or not all(isinstance(line, str) for line in lines):
            raise ValueError("two lines required")
        for line in lines:
            if not line.strip() or len(line.encode()) > 192 or any(
                ord(c) < 32 or ord(c) == 127 or c in '"\\[]${}|§' for c in line
            ):
                raise ValueError("invalid plain text")
    descriptor, = ROOT.glob("*.mod")
    site = ROOT / descriptor.stem
    mapping = (site / "mis/controls.txt").read_text(encoding="utf8").strip()
    name, channel = mapping.split("=")
    if not name or len(name) > 15 or channel != CHANNEL:
        raise ValueError("check control name and channel")
    if not (site / "common/inline_scripts/gi/third.txt").is_file():
        raise ValueError("missing directory slot")
    files = [descriptor, *sorted(site.rglob("*"))]
    if any(f.is_symlink() or not f.resolve().is_relative_to(ROOT) for f in files):
        raise ValueError("expected local files")
    if output.resolve().is_relative_to(ROOT):
        raise ValueError("choose an output outside mod/")
    with ZipFile(output, "x", ZIP_DEFLATED) as bundle:
        for path in files:
            if path.is_file():
                bundle.write(path, path.relative_to(ROOT).as_posix())


if __name__ == "__main__":
    pack(Path(sys.argv[1]))
