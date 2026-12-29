# SPDX-License-Identifier: MIT
"""Exercise both shipped processes in a synthetic, disposable game session."""
import argparse
from contextlib import contextmanager, ExitStack
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import time
from zipfile import ZipFile

LIN, SHEN, NEWS, PORT = "lin.departure", "shen.watch", "news.contact", "tideport.arrivals"


@contextmanager
def peer(script, box):
    proc = subprocess.Popen([sys.executable, "-X", "utf8", script, box, "--until-eof",
                             *(["--country", "0"] if script.name == "responder.py" else [])],
                            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        yield proc
    finally:
        try:
            stdout, _ = proc.communicate(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
            raise
        if proc.returncode:
            raise RuntimeError(script)
        proc.records = [json.loads(line) for line in stdout.splitlines()]


def ask(box, index, channel):
    nonce = f"{index:032x}"
    req = dict(type="mis.text.request", request_id=nonce, channel=channel)
    path = box / nonce
    tmp = path.with_suffix(".tmp")
    tmp.write_bytes((json.dumps(req, separators=(",", ":")) + "\n").encode())
    tmp.rename(path.with_suffix(".request"))
    out = path.with_suffix(".sent")
    deadline = time.monotonic() + 5
    while True:
        try:
            raw = out.read_bytes()
            break
        except (FileNotFoundError, PermissionError):
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise TimeoutError(req)
            time.sleep(min(.02, remaining))
    msg = json.loads(raw)
    lines = msg["lines"]
    if msg != dict(req, type="mis.text.response", lines=lines) or len(lines) != 2:
        raise ValueError(msg)
    print(json.dumps(msg, ensure_ascii=False))
    return lines


def check(out, root):
    mod = root / "mod"
    for name in ("galaxyinternet", "northpost", "starletter", "tideport"):
        with ZipFile(out / (name + ".zip")) as z:
            z.read(name + ".mod")
            z.read(name + "/descriptor.mod")
            z.extractall(mod)
    controls = {}
    for p in mod.glob("*/mis/controls.txt"):
        for row in p.read_text("utf8").splitlines():
            key, channel = row.split("=")
            if key in controls:
                raise ValueError(key)
            controls[key] = channel
    if controls != dict(gir4_p0body=LIN, gir4_r0post=LIN, gir4_p1body=SHEN,
                        gir4_r1post=SHEN, gir4_newstext=NEWS, tide_board=PORT):
        raise ValueError(controls)
    box = root / "GAME/mis/mailbox"
    box.mkdir(parents=True)
    log = root / "userdir/logs/game.log"
    log.parent.mkdir(parents=True)
    row = b"[03:21:09][effect_impl.cpp:1]: [2242.2.30] Log effect, file: events/gi_news.txt line: 14. GI_NEWS cautious country=00000000\n"
    log.write_bytes(row.replace(b"gi_news", b"other"))
    with ExitStack() as stack:
        main = stack.enter_context(peer(out / "responder.py", box))
        # Leave an unowned request present through every main-site poll.
        (box / ("0" * 32 + ".request")).write_bytes(
            b'{"type":"mis.text.request","request_id":"' + b'0'*32 + b'","channel":"other"}\n')
        guest = stack.enter_context(peer(out / "tideport.py", box))
        cases = [(LIN, "到站啦"), (SHEN, "刚交班"), (NEWS, "尚未收到"), (PORT, "03 号"),
                 (LIN, "回家了"), (NEWS, "2242年2月30日"), (PORT, "改停 07"),
                 (SHEN, "发芽"), (NEWS, "谨慎"), (PORT, "已靠泊")]
        for i, (channel, expected) in enumerate(cases, 1):
            if i == 6:
                log.write_bytes(row)
            if i == 9:
                log.write_bytes(row.replace(b"cautious", b"proactive"))
            lines = ask(box, i, channel)
            if expected not in "".join(lines):
                raise ValueError(lines)
    if (box / "contact.fact").read_bytes() != b"00000000 cautious 2242.2.30\n":
        raise ValueError("wrong first fact")
    if len(list(box.glob("*.sent"))) != len(cases):
        raise ValueError("unexpected reply")
    for proc in (main, guest):
        expected = [(i, ch) for i, (ch, _) in enumerate(cases, 1) if (ch == PORT) == (proc is guest)]
        if [(int(r["id"], 16), r["channel"]) for r in proc.records] != expected:
            raise ValueError(proc.records)
        print(proc.pid, expected)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    with TemporaryDirectory(dir=args.output) as temp:
        check(args.output, Path(temp).resolve())
    print("PASS")
