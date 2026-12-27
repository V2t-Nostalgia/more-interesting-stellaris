# SPDX-License-Identifier: MIT
"""Run with the frozen galaxyinternet.zip as the only argument."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest
from zipfile import ZipFile

from assemble import build, directory, read_site

HERE = Path(__file__).resolve().parent
EXAMPLE = HERE / "example/orchard"


class Directory(unittest.TestCase):
    def test_order_and_removal(self):
        key, orchard = read_site(EXAMPLE)
        second = ("rain", dict(name="雨季", image="GFX_gir4_media2", entry="rain.1"))
        pages = directory(BASE, [(key, orchard), second])
        first, last = pages["events/giindex.txt"].split("    id = giindex.2\n")
        self.assertIn("id = orchard.1", first)
        self.assertIn("name = gir4_more", first)
        self.assertIn("id = rain.1", last)
        self.assertIn("id = giindex.1", last)
        self.assertNotIn("name = gir4_more", last)
        back = "common/inline_scripts/gi/return_rain.txt"
        self.assertTrue(pages[back].startswith("option = { name = gir4_back "))
        self.assertIn("giindex.2", pages[back])
        self.assertIn("giindex.1", directory(BASE, [second])[back])

    def test_archives(self):
        before = BASE.read_bytes()
        with TemporaryDirectory() as work:
            out = Path(work)
            build(BASE, out / "on", [EXAMPLE])
            with ZipFile(out / "on/orchard.zip") as z:
                self.assertEqual(z.read("orchard/events/orchard.txt"),
                                 (EXAMPLE / "events/orchard.txt").read_bytes())
                self.assertFalse(any("inline_scripts/" in n or n.endswith(".json") for n in z.namelist()))
            with ZipFile(out / "on/giindex.zip") as z:
                self.assertIn(b"giindex.1", z.read("giindex/common/inline_scripts/gi/more.txt"))
            build(BASE, out / "off", [])
            self.assertEqual(list((out / "off").iterdir()), [])
            with self.assertRaises(ValueError):
                build(BASE, out / "duplicate", [EXAMPLE, EXAMPLE])
        self.assertEqual(before, BASE.read_bytes())

    def test_bad_entry(self):
        with TemporaryDirectory() as work:
            folder = Path(work) / "rain"
            folder.mkdir()
            data = dict(name="雨季", image="GFX_gir4_media2", entry="rain.1 }")
            (folder / "site.json").write_text(json.dumps(data), encoding="utf8")
            with self.assertRaises(ValueError):
                read_site(folder)


if __name__ == "__main__":
    BASE = Path(sys.argv.pop(1))
    unittest.main()
