# SPDX-License-Identifier: MIT
"""Create a standalone story and local responder in a new directory."""
import argparse
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
PALETTE = dict(zip('.oywrt', ('102239', 'ff9d40', 'ffe783', 'fff7df', 'd95949', '36bcb0')))


def build(out, source=HERE):
    declaration = (source / 'mailbox.txt').read_bytes()
    lines = declaration.decode('utf8').splitlines()
    if (len(lines) != 2 or not re.fullmatch(r'channel=[a-z0-9_-]{1,48}', lines[0])
            or not re.fullmatch(r'picture=GFX_[a-zA-Z0-9_]+', lines[1])):
        raise ValueError('check channel and picture in mailbox.txt')
    channel = lines[0].split('=', 1)[1]
    picture = lines[1].split("=", 1)[1]
    if len(picture) > 63 or len(declaration) > 160:
        raise ValueError('picture or declaration exceeds the mailbox format')
    body = (source / 'body.txt').read_text('utf-8-sig').removesuffix('\n')
    if (not body.strip() or len(body.encode()) > 384 or not body.isprintable()
            or any(c in body for c in '"\\[]$' + '{}|§')):
        raise ValueError('body.txt must be one plain line of 1 to 384 UTF-8 bytes')
    rows = (source / 'stamp.txt').read_text('utf-8-sig').splitlines()
    if not rows or not rows[0] or any(len(row) != len(rows[0]) or set(row) - PALETTE.keys() for row in rows):
        raise ValueError('stamp.txt needs a nonempty rectangle from .oywrt')
    width, height = len(rows[0]), len(rows)
    if width * height * 8 > 4096:
        raise ValueError('stamp exceeds the response budget')
    rgba = ''.join(PALETTE[c] + 'ff' for row in rows for c in row)

    # Keep the original request validation, atomic publication and stop protocol.
    original = (HERE.parent / 'responder.py').read_text('utf-8-sig')
    head, start, tail = original.partition('def generate(nonce,ch):')
    _, end, rest = tail.partition('def run(')
    if not start or not end:
        raise ValueError('use the matching mailbox responder')
    response = f'''def generate(nonce,ch):
    if ch != {channel!r}:
        raise ValueError("unexpected channel")
    return dict(type="mis.mailbox.response",request_id=nonce,channel=ch,
                body={body!r},image=dict(width={width},height={height},rgba={rgba!r}))

'''
    import json
    sample = dict(type="mis.mailbox.response", request_id="0"*32, channel=channel,
                  body=body, image=dict(width=width, height=height, rgba=rgba))
    if len(json.dumps(sample, ensure_ascii=False, separators=(',', ':')).encode()) + 1 > 4096:
        raise ValueError('body and stamp exceed the 4096-byte response budget')
    peer = head + response + end + rest
    compile(peer, 'responder.py', 'exec')
    files = {
        'descriptor.mod': source / 'descriptor.mod',
        'mis/mailbox.txt': source / 'mailbox.txt',
        'events/story.txt': source / 'story.txt',
        'localisation/simp_chinese/story_l_simp_chinese.yml': source / 'story_l_simp_chinese.yml',
    }
    for path in ('common/on_actions/story.txt', 'common/scripted_effects/local.txt',
                 'common/scripted_loc/story.txt', 'interface/m23story.gfx'):
        files[path] = source / path if (source / path).is_file() else HERE.parent / 'mod' / path
    data = {path: src.read_bytes() for path, src in files.items()}
    gfx = 'interface/m23story.gfx'
    if files[gfx] == HERE.parent / 'mod' / gfx:
        data[gfx] = data[gfx].replace(b'GFX_harbor40', picture.encode())
    if picture.encode() not in data[gfx] or picture.encode() not in data['events/story.txt']:
        raise ValueError('match the declared picture in the event and sprite definition')
    out.mkdir(parents=True)
    for path, raw in data.items():
        target = out / 'mod/inbox' / path
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_bytes(raw)
    (out / 'mod/inbox.mod').write_bytes(data['descriptor.mod'].rstrip() + b'\npath="mod/inbox"\n')
    (out / 'responder.py').write_bytes(peer.encode())
    print(out, channel, len(body.encode()), f'UTF-8 bytes, {width}x{height} RGBA')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('output', type=Path, help='new directory')
    cli.add_argument('--source', type=Path, default=HERE)
    args = cli.parse_args()
    build(args.output, args.source)
