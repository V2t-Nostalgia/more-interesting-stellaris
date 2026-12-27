# SPDX-License-Identifier: MIT
"""Replace the native film and its matching poster in a staged main-site ZIP."""
import struct
import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED


def replace(source, dest, movie, still):
    data = movie.read_bytes()
    poster = still.read_bytes()
    magic, w, h, count = struct.unpack_from("<4sIII", data)
    if (magic != b"MJF1" or not count or poster[:4] != b"DDS " or
            struct.unpack_from("<II", poster, 12) != (h, w)):
        raise ValueError("Expected matching MJF1 and DDS from eventfilm/import.py")
    assets = {"galaxyinternet/mis/event_videos/post.mjf": data,
              "galaxyinternet/gfx/gir4/post.dds": poster}
    with ZipFile(source) as z:
        if any(z.namelist().count(k) != 1 for k in assets):
            raise ValueError("Expected one post film and poster")
        with ZipFile(dest, "x", ZIP_DEFLATED) as out:
            for k in z.namelist():
                out.writestr(k, assets[k] if k in assets else z.read(k))
    print(w, h, count)


if __name__ == "__main__":
    replace(*map(Path, sys.argv[1:]))
