# SPDX-License-Identifier: MIT
"""Run from this directory with Python 3.11+."""
import json
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

from responder import CHANNEL, bulletin, encode

HERE = Path(__file__).resolve().parent


class Station(unittest.TestCase):
    def test_wiring(self):
        site = HERE / "mod/tideport"
        self.assertEqual((site / "mis/controls.txt").read_bytes(), f"tide_board={CHANNEL}\n".encode())
        event = (site / "events/tideport.txt").read_text(encoding="utf8")
        self.assertEqual(event.count("mis_refresh_text"), 1)
        self.assertIn(f'channel = "{CHANNEL}"', event)
        self.assertIn("id = gir4.7", event)
        self.assertIn('name = "tide_board"', (site / "interface/tideport.gui").read_text(encoding="utf8"))
        self.assertIn('custom_gui = "gi_site_c"', (site / "common/inline_scripts/gi/third.txt").read_text(encoding="utf8"))

    def test_peer(self):
        with tempfile.TemporaryDirectory() as folder:
            box = Path(folder).resolve()
            cmd = [sys.executable, "-I", "-B", "-X", "utf8", str(HERE / "responder.py"),
                   str(box), "--until-eof"]
            with subprocess.Popen(cmd, stdin=subprocess.PIPE) as peer:
                try:
                    def ask(i, channel):
                        key = f"{i:032x}"
                        stage = box / (key + ".tmp")
                        stage.write_bytes(encode(dict(type="mis.text.request", request_id=key, channel=channel)))
                        stage.rename(stage.with_suffix(".request"))
                        return stage.with_suffix(".sent")

                    other = ask(10, "other.station")
                    for i in range(4):
                        reply = ask(i, CHANNEL)
                        for _ in range(100):
                            if reply.exists():
                                break
                            time.sleep(.03)
                        self.assertEqual(json.loads(reply.read_bytes()), dict(
                            type="mis.text.response", request_id=reply.stem,
                            channel=CHANNEL, lines=bulletin(i)))
                    self.assertNotEqual(bulletin(0), bulletin(1))
                    self.assertEqual(bulletin(2), bulletin(3))
                    self.assertFalse(other.exists())
                finally:
                    peer.stdin.close()
                self.assertEqual(peer.wait(5), 0)


if __name__ == "__main__":
    unittest.main()
