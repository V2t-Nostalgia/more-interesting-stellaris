# SPDX-License-Identifier: MIT
"""Build a standalone country letter. Export the builder once to work off-tree."""
import argparse
import json
from pathlib import Path
import re

PEER = None


def peer_parts():
    if PEER is not None:
        return PEER
    source = Path(__file__).with_name('responder.py').read_text('utf-8-sig')
    head, start, tail = source.partition('def generate(nonce,ch):')
    _, end, rest = tail.partition('def run(')
    if not start or not end:
        raise ValueError('use the matching mailbox responder')
    return head, end + rest


def export(path):
    text = Path(__file__).read_text('utf-8-sig')
    with path.open('xb') as f:
        f.write(text.replace('\nPEER = None\n', f'\nPEER = {peer_parts()!r}\n', 1).encode())


def check(pattern, value):
    if not isinstance(value, str) or not re.fullmatch(pattern, value):
        raise ValueError(f'expected {pattern}, got {value!r}')
    return value


def plain(value):
    if (not isinstance(value, str) or not value.strip() or not value.isprintable()
            or any(c in value for c in '"\\[]$' + '{}|§')):
        raise ValueError('expected one line of unformatted text')
    return value


def build(source, out):
    spec = json.loads((source / 'letter.json').read_text('utf-8-sig'))
    name = check('[a-z][a-z0-9_]*', spec['name'])
    if re.fullmatch('con|prn|aux|nul|com[1-9]|lpt[1-9]', name):
        raise ValueError('reserved folder name')
    ch = check('[a-z0-9_-]{1,48}', spec['channel'])
    picture = check('GFX_[A-Za-z0-9_]+', spec['picture'])
    if len(picture) > 63:
        raise ValueError('picture exceeds the mailbox declaration field')
    texture = check(r'gfx/(?:[a-zA-Z0-9_-]+/)*[a-zA-Z0-9_-]+\.dds', spec['texture'])
    entry = check('[0-9]+', spec['entry'])
    declaration = f'channel={ch}\npicture={picture}\nname={name}\n'
    if len(declaration.encode()) > 160:
        raise ValueError('mailbox declaration exceeds 160 bytes')
    body = plain(spec['body'])
    if len(body.encode()) > 384:
        raise ValueError('body exceeds 384 bytes')
    rows = spec['stamp']
    if (not isinstance(rows, list) or not rows or not rows[0] or
            any(not isinstance(row, str) or len(row) != len(rows[0]) for row in rows)):
        raise ValueError('stamp must be a nonempty rectangle')
    w, h = len(rows[0]), len(rows)
    if w * h * 8 > 4096:
        raise ValueError('stamp exceeds the reply budget')
    colors = {check('.', k): check('[0-9a-f]{6}', v) + 'ff' for k, v in spec['colors'].items()}
    image = dict(width=w, height=h, rgba=''.join(colors[c] for row in rows for c in row))
    sample = dict(type='mis.mailbox.response', request_id='0'*32, channel=ch, body=body, image=image)
    if len(json.dumps(sample, ensure_ascii=False, separators=(',', ':')).encode()) + 1 > 4096:
        raise ValueError('reply exceeds 4096 bytes')

    head, tail = peer_parts()
    # Keep the shared request checks, atomic publisher and stop protocol.
    call = 'run(args.inbox,stop,args.channel)'
    if call not in tail:
        raise ValueError('use the matching mailbox responder')
    tail = tail.replace(call, f'run(args.inbox,stop,{{{ch!r}}} if args.channel is None or {ch!r} in args.channel else set())')
    peer = head + f'''def generate(nonce,ch):
    if ch != {ch!r}:
        raise ValueError("unexpected channel")
    return dict(type="mis.mailbox.response",request_id=nonce,channel=ch,
                body={body!r},image={image!r})

''' + tail
    compile(peer, 'responder.py', 'exec')

    title = plain(spec['title'])
    loc = ['\ufeffl_simp_chinese:', f' {name}.body:0 "[Root.{name}_desc]"',
           f' {name}_paper:0 "{plain(spec["paper"])}"', f' {name}.title:0 "{title}"']
    for key, label in spec['options'].items():
        check('[a-z][a-z0-9_]*', key)
        if key in ('title', 'body'):
            raise ValueError('option conflicts with title or body')
        loc.append(f' {name}.{key}:0 "{plain(label)}"')
    story = (source / 'story.txt').read_text('utf-8-sig')
    story = story.replace('@NAME@', name).replace('@PICTURE@', picture)
    descriptor = f'name="{name}"\nsupported_version="4.6.*"\n'
    pulse = f"""namespace = {name}_mailbox

event = {{
    id = {name}_mailbox.975
    hide_window = yes
    is_triggered_only = yes
    trigger = {{
        is_multiplayer = yes
        any_country = {{ is_ai = no }}
    }}
    immediate = {{ fire_on_action = {{ on_action = on_{name}_mailbox_dispatch }} }}
}}
"""
    files = {
        f'events/{name}_pulse.txt': pulse,
        'descriptor.mod': descriptor,
        'mis/mailbox.txt': declaration,
        f'events/{name}.txt': story.rstrip() + '\n',
        f'common/on_actions/{name}.txt': f'on_single_player_save_game_load = {{ events = {{ {name}.{entry} }} }}\n'
            f'on_monthly_pulse = {{ events = {{ {name}_mailbox.975 }} }}\non_{name}_mailbox_dispatch = {{ events = {{ {name}.{entry} }} }}\n',
        f'common/scripted_loc/{name}.txt': f'defined_text = {{ name = {name}_desc default = {name}_paper }}\n',
        f'localisation/simp_chinese/{name}_l_simp_chinese.yml': '\n'.join(loc) + '\n',
        f'interface/{name}.gfx': f'''spriteTypes = {{
    spriteType = {{
        name = "{picture}"
        textureFile = "{texture}"
        masking_texture = "gfx/interface/situation_log/event_mask.dds"
        alwaystransparent = yes
    }}
}}
''',
    }
    out.mkdir(parents=True)
    for path, text in files.items():
        dest = out / 'mod' / name / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(text.encode())
    (out / 'mod' / (name + '.mod')).write_bytes((descriptor + f'path="mod/{name}"\n').encode())
    (out / 'responder.py').write_bytes(peer.encode())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--export', type=Path)
    parser.add_argument('source', type=Path, nargs='?')
    parser.add_argument('output', type=Path, nargs='?')
    args = parser.parse_args()
    if args.export and not args.source and not args.output:
        export(args.export)
    elif not args.export and args.source and args.output:
        build(args.source, args.output)
    else:
        parser.error('provide SOURCE OUTPUT or --export FILE')

