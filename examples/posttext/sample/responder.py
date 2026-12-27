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
# channel -> (simulated delay in seconds, independent editorial rotation)
feeds={
    "shen.watch": (.18, cycle([
        ("刚交班。巡逻艇捎回一袋种子。","明早在舰桥窗边种下第一颗。"),
        ("第一颗已经发芽了。","轮值的同事给它起名叫星期三。"),
    ])),
    "lin.departure": (2.65, cycle([
        ("到站啦，妈妈撑着黄伞来接我。","雨水把车站的灯揉成一条小河。"),
        ("回家了，黄伞还在门口滴水。","厨房里已经飘出桂花的香味。"),
    ])),
}
def generate(nonce,ch):
    a,b=next(feeds[ch][1])
    return dict(type="mis.text.response",request_id=nonce,channel=ch,
                lines=[a,b+"  "+secrets.token_hex(3)])

def run(box,stop,channels=None):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    pending={}
    while not stop.wait(.04):
        for p in box.glob("*.request"):
            out=p.with_suffix('.sent')
            if out.exists() or p in pending:continue
            try:
                nonce,ch=parse(p)
            except (OSError, ValueError, KeyError, TypeError):
                continue
            if channels is not None and ch not in channels:continue
            if ch not in feeds:continue
            received=time.monotonic_ns()
            pending[p]=(received,nonce,ch)
        for p,(received,nonce,ch) in list(pending.items()):
            if time.monotonic_ns()-received < feeds[ch][0]*1e9:continue
            out=p.with_suffix('.sent')
            del pending[p]
            try:
                if out.exists() or parse(p)!=(nonce,ch):continue
            except (OSError, ValueError, KeyError, TypeError):
                continue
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
    ap.add_argument('--channel',action='append',help='approved channel, repeat for each shared-inbox assignment')
    args=ap.parse_args()
    if args.channel and any(ch not in feeds for ch in args.channel):
        ap.error("invalid or unsupported channel")
    stop=threading.Event()
    if args.until_eof:
        def watch():
            sys.stdin.buffer.read()
            stop.set()
        threading.Thread(target=watch,daemon=True).start()
    try:run(args.inbox,stop,args.channel)
    except KeyboardInterrupt:pass

