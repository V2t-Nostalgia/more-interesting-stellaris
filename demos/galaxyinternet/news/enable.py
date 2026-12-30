# SPDX-License-Identifier: MIT
"""Splice a reviewed joint peer into a standalone local newsroom peer."""
from pathlib import Path
import sys


def enable(peer):
    start = peer.index('                log=box.parents[2]')
    end = peer.index('            else:\n                msg=generate(nonce,ch)', start)
    peer = peer[:start] + '''                msg = desk.poll(nonce, ch)
''' + peer[end:]
    sent = '            tmp.rename(out)'
    if peer.count(sent) != 1:
        raise ValueError('expected a single joint publication')
    peer = peer.replace(sent, sent + """
            if ch == 'news.contact' and (news_nonce is None or nonce[16:] > news_nonce[16:]):
                news_nonce = nonce""")
    marker = '    pending={}'
    if peer.count(marker) != 1 or 'def dispatch_news(' not in peer:
        raise ValueError("expected joint.py output")
    peer = peer.replace(marker, '    desk = Desk(box)\n    news_nonce = None\n' + marker)
    loop = '    while not stop.wait(.04):'
    if peer.count(loop) != 1:
        raise ValueError('expected joint loop')
    peer = peer.replace(loop, loop + """
        update = desk.tick()
        if update:
            print(json.dumps(dict(edition=update, subscription=news_nonce,
                                  at=time.perf_counter_ns()), ensure_ascii=False), flush=True)
            if news_nonce:
                publish(box, news_nonce, update['channel'], update['lines'])
""")
    code = Path(__file__).with_name('desk.py').read_text('utf8')
    helper = Path(__file__).resolve().parents[3] / 'examples/posttext/sample/publish.py'
    code = helper.read_text('utf8') + '\n' + code
    if peer.count('def run(box,stop):') != 1:
        raise ValueError('expected a single joint runner')
    result = peer.replace('def run(box,stop):', code + '\n\ndef run(box,stop):')
    compile(result, 'responder.py', 'exec')
    return result


def decision(script):
    anchor = '        owner = { country_event = { id = gir4.1 } }'
    if script.count(anchor) != 1 or 'GI_LOCAL_OPEN' in script:
        raise ValueError('expected original gi_open decision')
    return script.replace(anchor, '        log = "GI_LOCAL_OPEN country=[Owner.GiNews7][Owner.GiNews6][Owner.GiNews5][Owner.GiNews4][Owner.GiNews3][Owner.GiNews2][Owner.GiNews1][Owner.GiNews0]"\n' + anchor)


def feed(controls):
    """The local feed and its quote carry the same agency story."""
    rows = controls.splitlines()
    if rows.count('gir4_newstext=news.contact') != 1:
        raise ValueError('missing news binding')
    for name in ('gir4_p4body', 'gir4_r4post'):
        entry = name + '=news.contact'
        if entry in rows:
            continue
        if any(row.startswith(name + '=') for row in rows):
            raise ValueError('conflicting agency binding')
        rows.append(entry)
    return '\n'.join(rows) + '\n'


def local_agency(gui):
    """Optional placement when the dynamic Following tab replaces the old agency lane."""
    import re
    rows = gui.splitlines(keepends=True)
    for i, row in enumerate(rows):
        if not re.search(r'name = "gir4_(p8name|r8author)"', row):
            continue
        for j in range(i - 1, max(i - 6, -1), -1):
            if 'GFX_gir4_face4"' in rows[j]:
                rows[j] = rows[j].replace('GFX_gir4_face4"', 'GFX_gir4_face5"')
                break
        if 'p8name' in row:
            rows[i] = re.sub(r'maxWidth = [0-9]+', 'maxWidth = 130', row)
            rows[i+1] = re.sub(r'x = [0-9]+', 'x = 420', rows[i+1])
    gui = ''.join(rows)
    for prefix in ('p', 'r'):
        gui = gui.replace('text = "gir4_' + prefix + '8', 'text = "gir4_' + prefix + '4')
    return gui.replace('name = "gir4_p8body"', 'name = "gir4_p4body"').replace(
        'name = "gir4_r8post"', 'name = "gir4_r4post"')


def agency(text):
    """Replace the static agency placeholders, including old story-specific replies."""
    labels = {
        'p4by': '§L本局报道§!', 'p4time': '§L银河新闻§!',
        'p4body': '银河新闻尚未收到本国通报。',
        'p4like': '', 'p4reply': '', 'p4share': '',
        'r4meta': '§L本局报道§!', 'r4post': '银河新闻尚未收到本国通报。',
        'r4header': '§E稿源说明§!', 'r4reply0': '快讯取自本国政策通报。',
        'r4reply1': '后续报道为本地供稿程序提供的试验稿。',
        'newsmeta': '§E银河通讯社    本国通报与试验报道§!',
    }
    import re
    for key, label in labels.items():
        text = re.sub(r'(?m)^( gir4_' + key + r':0 )".*"$',
                      lambda m: m[1] + '"' + label + '"', text)
    return text


if __name__ == '__main__':
    root = Path(sys.argv[1])
    peer = root / 'responder.py'
    event = root / 'site/common/decisions/gi_open.txt'
    controls = root / 'site/mis/controls.txt'
    bindings = feed(controls.read_text('utf8'))
    program = enable(peer.read_text('utf8'))
    script = decision(event.read_text('utf8'))
    loc = root / 'site/localisation/simp_chinese/gir4_l_simp_chinese.yml'
    loc.write_bytes(agency(loc.read_text('utf-8-sig')).encode('utf-8-sig'))
    controls.write_bytes(bindings.encode())
    peer.write_bytes(program.encode())
    event.write_bytes(script.encode())
