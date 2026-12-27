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
    if not re.fullmatch('[0-9a-f]{32}',nonce) or not re.fullmatch('[a-z0-9_-]{1,48}',ch):
        raise ValueError("invalid request fields")
    if raw!=encode(dict(type="mis.mailbox.request",request_id=nonce,channel=ch)):
        raise ValueError("request does not match envelope")
    return nonce,ch

def generate(nonce,ch):
    # Replace this function to provide a channel-specific local presentation.
    mark=secrets.token_hex(4)
    heading="港报" if ch.startswith("harbor_") else "来信"
    data=bytearray()
    for y in range(12):
        for x in range(16):
            bit=(int(mark,16)>>(31-(y//3*8+x//2)))&1
            data.extend((245,177,45,255) if bit else (17,41,89,255))
    return dict(type="mis.mailbox.response",request_id=nonce,channel=ch,
                body=heading+" "+mark,image=dict(width=16,height=12,rgba=data.hex()))

def run(box,stop,channels=None):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    while not stop.wait(.04):
        for p in box.glob("*.request"):
            out=p.with_suffix('.sent')
            if out.exists():continue
            try:
                nonce,ch=parse(p)
            except (OSError, ValueError, KeyError, TypeError):
                continue
            if channels is not None and ch not in channels:continue
            received=time.monotonic_ns()
            msg=generate(nonce,ch)
            tmp=p.with_suffix(".pending")
            with tmp.open('xb') as f:f.write(encode(msg))
            if out.exists():raise FileExistsError(out)
            tmp.rename(out)
            print(json.dumps(dict(pid=os.getpid(),received=received,published=time.monotonic_ns(),
                             id=nonce,channel=ch,body=msg["body"]),ensure_ascii=False),flush=True)

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument('inbox',type=Path)
    ap.add_argument('--until-eof',action='store_true')
    ap.add_argument('--channel',action='append',help='approved channel, repeat for each shared-inbox assignment')
    args=ap.parse_args()
    if args.channel and any(not re.fullmatch("[a-z0-9_-]{1,48}",ch) for ch in args.channel):
        ap.error("invalid or unsupported channel")
    stop=threading.Event()
    if args.until_eof:
        def watch():
            sys.stdin.buffer.read()
            stop.set()
        threading.Thread(target=watch,daemon=True).start()
    try:run(args.inbox,stop,args.channel)
    except KeyboardInterrupt:pass

