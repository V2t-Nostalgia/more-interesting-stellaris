# SPDX-License-Identifier: MIT
"""Splice a reviewed joint peer into a standalone local newsroom peer."""
from pathlib import Path
import sys


def enable(peer):
    start = peer.index('                log=box.parents[2]')
    end = peer.index('            else:\n                msg=generate(nonce,ch)', start)
    peer = peer[:start] + '''                msg = desk.poll(nonce, ch)
                if msg is None:
                    continue
''' + peer[end:]
    marker = '    pending={}'
    if peer.count(marker) != 1 or 'def dispatch_news(' not in peer:
        raise ValueError("expected joint.py output")
    peer = peer.replace(marker, '    desk = Desk(box)\n' + marker)
    code = Path(__file__).with_name('desk.py').read_text('utf8')
    result = peer.replace('def run(box,stop):', code + '\n\ndef run(box,stop):')
    compile(result, 'responder.py', 'exec')
    return result


def decision(script):
    anchor = '        owner = { country_event = { id = gir4.1 } }'
    if script.count(anchor) != 1 or 'GI_LOCAL_OPEN' in script:
        raise ValueError('expected original gi_open decision')
    return script.replace(anchor, '        log = "GI_LOCAL_OPEN"\n' + anchor)


if __name__ == '__main__':
    root = Path(sys.argv[1])
    peer = root / 'responder.py'
    event = root / 'site/common/decisions/gi_open.txt'
    program = enable(peer.read_text('utf8'))
    script = decision(event.read_text('utf8'))
    peer.write_bytes(program.encode())
    event.write_bytes(script.encode())
