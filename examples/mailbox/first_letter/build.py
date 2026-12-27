# SPDX-License-Identifier: MIT
"""Create a standalone story and local responder in a new directory."""
import argparse
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
PALETTE = dict(zip('.oywrt', ('102239', 'ff9d40', 'ffe783', 'fff7df', 'd95949', '36bcb0')))


def build(out):
    lines = (HERE / 'mailbox.txt').read_text('utf8').splitlines()
    if (len(lines) != 2 or not re.fullmatch(r'channel=[a-z0-9_-]{1,48}', lines[0])
            or lines[1] != 'picture=GFX_harbor40'):
        raise ValueError('check channel and picture in mailbox.txt')
    channel = lines[0].split('=', 1)[1]
    body = (HERE / 'body.txt').read_text('utf-8-sig').removesuffix('\n')
    if (not body.strip() or len(body.encode()) > 384 or not body.isprintable()
            or any(c in body for c in '"\\[]$' + '{}|§')):
        raise ValueError('body.txt must be one plain line of 1 to 384 UTF-8 bytes')
    rows = (HERE / 'stamp.txt').read_text('utf-8-sig').splitlines()
    if len(rows) != 12 or any(len(row) != 16 or set(row) - PALETTE.keys() for row in rows):
        raise ValueError('stamp.txt needs 12 rows of 16 pixels from .oywrt')
    rgba = ''.join(PALETTE[c] + 'ff' for row in rows for c in row)

    # Keep the original request validation, atomic publication and stop protocol.
    original = (HERE.parent / 'responder.py').read_text('utf-8-sig')
    head, start, tail = original.partition('def generate(nonce,ch):')
    _, end, rest = tail.partition('def run(box,stop):')
    if not start or not end:
        raise ValueError('use the matching mailbox responder')
    response = f'''def generate(nonce,ch):
    if ch != {channel!r}:
        raise ValueError("unexpected channel")
    return dict(type="mis.mailbox.response",request_id=nonce,channel=ch,
                body={body!r},image=dict(width=16,height=12,rgba={rgba!r}))

'''
    peer = head + response + end + rest
    compile(peer, 'responder.py', 'exec')
    files = {
        'descriptor.mod': HERE / 'descriptor.mod',
        'mis/mailbox.txt': HERE / 'mailbox.txt',
        'events/story.txt': HERE / 'story.txt',
        'localisation/simp_chinese/story_l_simp_chinese.yml': HERE / 'story_l_simp_chinese.yml',
    }
    for path in ('common/on_actions/story.txt', 'common/scripted_effects/local.txt',
                 'common/scripted_loc/story.txt', 'interface/m23story.gfx'):
        files[path] = HERE.parent / 'mod' / path
    data = {path: src.read_bytes() for path, src in files.items()}
    out.mkdir(parents=True)
    for path, raw in data.items():
        target = out / 'mod/inbox' / path
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_bytes(raw)
    (out / 'mod/inbox.mod').write_bytes(data['descriptor.mod'].rstrip() + b'\npath="mod/inbox"\n')
    (out / 'responder.py').write_bytes(peer.encode())
    print(out, channel, len(body.encode()), 'UTF-8 bytes, 16x12 RGBA')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('output', type=Path, help='new directory')
    build(cli.parse_args().output)
