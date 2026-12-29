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

CHANNEL = "news.contact"
COPY = {
    "cautious": ("谨慎", "首次接触防御提高 2 点。"),
    "proactive": ("积极", "首次接触速度提高 10%。"),
}

def report(fact):
    if fact is None:
        return ["银河新闻尚未收到本国政策变更通报。", "有新消息时，请刷新本页。"]
    match = re.fullmatch(rb"(proactive|cautious) ([0-9]{4})\.([0-9]{1,2})\.([0-9]{1,2})\n", fact)
    if not match:
        raise ValueError("invalid contact fact")
    key, y, m, day = match.groups()
    if not (1 <= int(m) <= 12 and 1 <= int(day) <= 30):
        raise ValueError("invalid game date")
    title, detail = COPY[key.decode()]
    return [f"{int(y)}年{int(m)}月{int(day)}日　本国调整首次接触协议。", f"即日起采用{title}协议，{detail}"]

def generate(nonce, ch, box, country):
    path = box / "contact.fact"
    fact = None
    if path.exists():
        meta = path.lstat()
        if not stat.S_ISREG(meta.st_mode) or meta.st_size > 41 or meta.st_nlink != 1:
            raise ValueError("unexpected fact file")
        if type(country) is int and 0 <= country < 0xffffffff:
            owner, _, body = path.read_bytes().partition(b" ")
            if owner == f"{country:08x}".encode():
                fact = body
    return dict(type="mis.text.response", request_id=nonce, channel=ch, lines=report(fact))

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
            if ch != CHANNEL:
                continue
            msg=generate(nonce,ch,box,args.country)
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
    ap.add_argument('--country',type=int)
    args=ap.parse_args()
    stop=threading.Event()
    if args.until_eof:
        def watch():
            sys.stdin.buffer.read()
            stop.set()
        threading.Thread(target=watch,daemon=True).start()
    try:run(args.inbox,stop)
    except KeyboardInterrupt:pass
