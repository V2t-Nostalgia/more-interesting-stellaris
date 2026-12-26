# SPDX-License-Identifier: MIT
"""Local presentation peer. Use a fresh, private inbox per game."""
import argparse, json, os, re, secrets, stat, sys, threading, time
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

from itertools import cycle
updates=cycle([
    ("刚把相机贴上舷窗，地球就从云里露出来了。","新北京的朋友们，猜猜哪盏灯是我家？"),
    ("落地了。刚才那片云底下，原来在下小雨。","爸带了两把伞，在到达口等我。"),
    ("到家了，阳台上那盆薄荷还活着。","今晚先洗照片，明早再发日出。"),
])
def generate(nonce,ch):
    if ch!="lin.departure":raise ValueError("unknown post")
    # A fresh update, created only after receiving a valid request.
    stamp=secrets.token_hex(3)
    time.sleep(2.6)
    a,b=next(updates)
    return dict(type="mis.text.response",request_id=nonce,channel=ch,lines=[a,b+"  "+stamp])

def run(box,stop):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    while not stop.wait(.04):
        for p in box.glob("*.request"):
            out=p.with_suffix('.sent')
            if out.exists():continue
            nonce,ch=parse(p)
            received=time.monotonic_ns()
            msg=generate(nonce,ch)
            tmp=p.with_suffix(".pending")
            with tmp.open('xb') as f:f.write(encode(msg))
            if out.exists():raise FileExistsError(out)
            tmp.rename(out)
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

