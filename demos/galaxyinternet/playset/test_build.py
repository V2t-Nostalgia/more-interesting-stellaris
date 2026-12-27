# SPDX-License-Identifier: MIT
"""Run against base/pack.py output. Tests never start a responder."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build import GI, build, digest, merge
from verify import verify


class Plan(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory(dir=Path.cwd())
        self.addCleanup(work.cleanup)
        self.root = Path(work.name).resolve()

    def fixture(self, name, channel):
        work = self.root / name
        folder = work / "mod" / name
        original = GI / "directory/example/orchard"
        for path in original.rglob("*"):
            if path.is_file():
                target = folder / path.relative_to(original).as_posix().replace("orchard", name)
                target.parent.mkdir(parents=True, exist_ok=True)
                text = path.read_text("utf8").replace("orchard", name)
                if path.parent.name == "events":
                    text = text.replace('hidden_effect = { country_event = { id = ' + name + '.1',
                                        'hidden_effect = { mis_refresh_text = { channel = "' +
                                        channel + '" } country_event = { id = ' + name + '.1', 1)
                target.write_bytes(text.encode())
        folder.with_suffix(".mod").write_bytes(original.with_suffix(".mod").read_bytes().replace(
            b"orchard", name.encode()))
        (folder / "mis").mkdir()
        (folder / "mis/controls.txt").write_bytes(f"{name}_body={channel}\n".encode())
        (work / "responder.py").write_text("raise RuntimeError('must not execute')\n", "utf8")
        return str(work)

    def test_selection(self):
        a = self.fixture("one", "one.feed")
        b = self.fixture("two", "two.feed")
        for label, chosen, page in (("both", [a, b], 2), ("one-left", [b], 1)):
            out = self.root / label
            plan = build(BASE, out, chosen)
            self.assertTrue(all(p["approved"] is False for p in plan["programs"]))
            with ZipFile(out / "packages/giindex.zip") as z:
                self.assertIn(f"id = giindex.{page} ", z.read(
                    "giindex/common/inline_scripts/gi/return_two.txt").decode())
            pin = digest((out / "review.json").read_bytes())
            self.assertEqual(verify(out, pin), plan["order"])
        self.assertNotIn("one", plan["order"])
        (Path(b) / "responder.py").write_bytes(b"changed")
        with self.assertRaises(ValueError):
            verify(out, pin)

    def test_conflicts(self):
        a = self.fixture("one", "same.channel")
        b = self.fixture("two", "same.channel")
        for selected in ([a, b], [a, a], ["tideport", "tideport"]):
            out = self.root / "bad"
            with self.assertRaises(ValueError):
                build(BASE, out, selected)
            self.assertFalse(out.exists())
        (Path(a) / "responder.py").unlink()
        with self.assertRaises(ValueError):
            build(BASE, out, [a])

    def test_controls(self):
        names, routes = {}, {}
        self.assertEqual(merge("a", b"title=a.x\r\nbody=a.x", names, routes), ["a.x"])
        for row in (b"title=b", b"body2=a.x", b"bad=two words", b"x" * 16 + b"=y"):
            with self.assertRaises(ValueError):
                merge("b", row, names, routes)

    def test_no_extra_sites(self):
        out = self.root / "empty"
        self.assertEqual(build(BASE, out, [])["order"], ["galaxyinternet"])
        self.assertFalse((out / "packages/giindex.zip").exists())
        self.assertEqual(len(json.loads((out / "review.json").read_bytes())["programs"]), 1)


if __name__ == "__main__":
    BASE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
