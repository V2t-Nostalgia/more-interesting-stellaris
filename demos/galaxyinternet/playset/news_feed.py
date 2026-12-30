# SPDX-License-Identifier: MIT
"""Compose the reviewed newsroom and social channels before playset/build.py."""
from argparse import ArgumentParser
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import sys

GI = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(GI))
from news import enable
from voices import mount
from firmament.finish import finish


def compose(source, joint, output):
    """Input is a trusted themed ZIP and the unchanged joint.py responder."""
    code = mount.peer(enable.enable(joint.read_text(encoding="utf8")))
    compile(code, "responder.py", "exec")
    edits = {
        "mis/controls.txt": (enable.feed, "utf8"),
        "interface/gir4.gui": (enable.local_agency, "utf8"),
        "localisation/simp_chinese/gir4_l_simp_chinese.yml": (enable.agency, "utf-8-sig"),
    }
    if output.exists():
        raise FileExistsError(output)
    with TemporaryDirectory(dir=output.parent) as tmp:
        stage = Path(tmp) / "stage"
        stage.mkdir()
        ready = Path(tmp) / "ready.zip"
        with ZipFile(source) as src, ZipFile(ready, "x", ZIP_DEFLATED) as out:
            names = src.namelist()
            if len(names) != len(set(names)):
                raise ValueError("duplicate member")
            for name in names:
                data = src.read(name)
                rel = name.removeprefix("galaxyinternet/")
                if rel in edits and name.startswith("galaxyinternet/"):
                    transform, encoding = edits.pop(rel)
                    data = transform(data.decode(encoding)).encode(encoding)
                out.writestr(name, mount.resource(name, data))
            out.writestr("galaxyinternet/localisation/english/gir4_l_english.yml",
                         (GI / "voices/gir4_l_english.yml").read_bytes())
            if edits:
                raise ValueError(sorted(edits))
        finish(ready, stage / "base-media.zip")
        (stage / "responder.py").write_bytes(code.encode())
        stage.rename(output)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("themed", type=Path)
    parser.add_argument("joint_peer", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    compose(args.themed, args.joint_peer, args.output)
