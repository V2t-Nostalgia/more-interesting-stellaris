# SPDX-License-Identifier: MIT
"""Publish an edition for a text request already accepted by this site's peer."""
import json, os, re, tempfile
from pathlib import Path

def publish(box, nonce, channel, lines):
    if not re.fullmatch('[0-9a-f]{32}', nonce) or not re.fullmatch('[a-z0-9_.-]{1,48}',channel):
        raise ValueError('route')
    if not isinstance(lines,list) or not 1 <= len(lines) <= 2:
        raise ValueError('lines')
    for line in lines:
        if not isinstance(line,str) or not line.strip() or len(line.encode())>192 or any(
                ord(c)<32 or ord(c)==127 or c in '"\\[]§$'+'{}|' for c in line):
            raise ValueError('line')
    box=Path(box)
    req=dict(type='mis.text.request',request_id=nonce,channel=channel)
    def packet(m):
        return (json.dumps(m,ensure_ascii=False,separators=(',',':'))+'\n').encode()
    path=box/(nonce+'.request')
    if path.is_symlink() or path.read_bytes()!=packet(req):
        raise ValueError('request')
    with tempfile.NamedTemporaryFile(dir=box,delete=False) as f:
        tmp=Path(f.name)
        f.write(packet(dict(req,type='mis.text.response',lines=lines)))
    try:
        os.replace(tmp,box/(nonce+'.latest'))
    finally:
        tmp.unlink(missing_ok=True)
