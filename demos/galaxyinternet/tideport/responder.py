# SPDX-License-Identifier: MIT
"""Local presentation peer. Use a fresh, private inbox per game."""
import argparse, json, os, re, stat, sys, threading, time
from pathlib import Path

def encode(obj):
    return (json.dumps(obj,ensure_ascii=False,separators=(',',':'))+'\n').encode()

def parse(path):
    meta=path.lstat()
    if not stat.S_ISREG(meta.st_mode) or meta.st_size>256 or meta.st_nlink!=1:
        raise ValueError("unexpected request file")
    raw=path.read_bytes()
    req=json.loads(raw)
    nonce=path.stem
    ch=req['channel']
    if not re.fullmatch('[0-9a-f]{32}',nonce) or not re.fullmatch('[a-z0-9_.-]{1,48}',ch):
        raise ValueError("invalid request fields")
    if raw!=encode(dict(type="mis.text.request",request_id=nonce,channel=ch)):
        raise ValueError("request does not match envelope")
    return nonce,ch

CHANNEL = "tideport.arrivals"

# Each explicit refresh advances this local, fictional journey one stop.
BULLETINS = [
    ("17:40　白鹭号 TP 206　预计 18:05 到港", "接站请前往 03 号廊桥，行李在 2 号转盘领取。"),
    ("17:58　白鹭号 TP 206　改停 07 号廊桥", "03 号廊桥临时检修。接站旅客请沿蓝线向东走。"),
    ("18:04　白鹭号 TP 206　已靠泊 07 号廊桥", "旅客正在下船。末班接驳车将于 18:20 从东门发车。"),
]


def bulletin(index):
    return list(BULLETINS[min(index, len(BULLETINS) - 1)])


def run(box,stop):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    index = 0
    while not stop.wait(.04):
        for p in box.glob("*.request"):
            out=p.with_suffix('.sent')
            if out.exists():continue
            try:
                nonce,ch=parse(p)
            except (OSError, ValueError, KeyError, TypeError):
                continue
            received=time.monotonic_ns()
            if ch != CHANNEL:
                continue
            msg=dict(type="mis.text.response", request_id=nonce, channel=ch, lines=bulletin(index))
            tmp=p.with_suffix(".pending")
            with tmp.open('xb') as f:f.write(encode(msg))
            if out.exists():raise FileExistsError(out)
            tmp.rename(out)
            index += 1
            print(json.dumps(dict(pid=os.getpid(),received=received,published=time.monotonic_ns(),
                             id=nonce,channel=ch,lines=msg["lines"]),ensure_ascii=False),flush=True)

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument('inbox',type=Path)
    ap.add_argument('--until-eof',action='store_true')
    args=ap.parse_args()
    stop=threading.Event()
    if args.until_eof:
        def watch():
            sys.stdin.buffer.read()
            stop.set()
        threading.Thread(target=watch,daemon=True).start()
    try:run(args.inbox,stop)
    except KeyboardInterrupt:pass
