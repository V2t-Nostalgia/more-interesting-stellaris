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
    "harbor.route": (1.9,cycle([
        ("白鹭号已靠泊，东航道暂时关闭。","请从红色浮标以西进港。"),
        ("白鹭号已离港，东航道恢复通行。","首班渡轮将在七号码头接客。"),
    ])),
    "harbor.wind": (.24,cycle([
        ("灯塔测得东北风三级，海面有薄雾。","能见度四海里，午后转晴。"),
    ])),
}
def generate(nonce,ch):
    a,b=next(feeds[ch][1])
    return dict(type="mis.text.response",request_id=nonce,channel=ch,
                lines=[a,b+"  "+secrets.token_hex(3)])

def run(box,stop):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    pending={}
    while not stop.wait(.04):
        for p in box.glob("*.request"):
            out=p.with_suffix('.sent')
            if out.exists() or p in pending:continue
            nonce,ch=parse(p)
            received=time.monotonic_ns()
            pending[p]=(received,nonce,ch)
        for p,(received,nonce,ch) in list(pending.items()):
            if time.monotonic_ns()-received < feeds[ch][0]*1e9:continue
            out=p.with_suffix('.sent')
            if parse(p)!=(nonce,ch):raise ValueError("changed request")
            msg=generate(nonce,ch)
            del pending[p]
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

