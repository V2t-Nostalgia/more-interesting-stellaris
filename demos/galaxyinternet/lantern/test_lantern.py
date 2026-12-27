# SPDX-License-Identifier: MIT
"""Offline smoke test. Runs only the bundled tideport-derived example."""
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

GI = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(GI / name) for name in ("lantern", "base", "playset")]
from edition import build as edition
from build import build
from check import ask, peer


def smoke(base, root):
    for mode in ("static", "policy", "news", "peer"):
        work = root / mode
        out = root / (mode + "-plan")
        edition(work, mode)
        review = build(base, out, [str(work), "orchard"])
        assert [p["owner"] for p in review["programs"]] == (
            ["galaxyinternet", "lantern"] if mode == "peer" else ["galaxyinternet"])
        with ZipFile(out / "packages/lantern.zip") as z:
            script = z.read("lantern/events/lantern.txt").decode()
            gui = z.read("lantern/interface/lantern.gui").decode()
            assert script.count("inline_script = gi/return_lantern") == 2
            assert ("has_policy_flag = first_contact_cautious" in script) == (mode == "policy")
            assert ('name = "gir4_newstext"' in gui) == (mode == "news")
            assert ("lantern.letters" in script) == (mode == "peer")
        with ZipFile(out / "packages/giindex.zip") as z:
            for name, flag in (("givisits", "seen"), ("gistars", "star")):
                events = z.read(f"giindex/events/{name}.txt").decode()
                for key in ("lantern", "orchard"):
                    assert f"has_country_flag = gi_{flag}_{key} " in events
                    assert f"id = {key}.1 " in events
            back = z.read("giindex/common/inline_scripts/gi/return_lantern.txt").decode()
            assert "giindex.1 " in back and "remove_country_flag = gi_star_lantern " in back
        print(mode, review["order"])
    box = root / "mailbox"
    box.mkdir()
    with peer(root / "peer/responder.py", box):
        assert "领航员" in ask(box, 1, "lantern.letters")[0]
        assert "已归还" in ask(box, 2, "lantern.letters")[1]


if __name__ == "__main__":
    with TemporaryDirectory() as d:
        smoke(Path(sys.argv[1]), Path(d).resolve())
