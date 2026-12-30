# SPDX-License-Identifier: MIT
"""Assemble into the existing reviewed site before computing its hashes."""
import re
from pathlib import Path

HERE = Path(__file__).parent


def feed_layout(gui):
    # Leave a gutter between the rank and headline and keep profile text
    # to the left of the follow button. Names share one column in both locales.
    def resize(m):
        key, line = m[1], m[0]
        if key.startswith('heat'):
            line = re.sub(r'position = \{[^}]+\}', 'position = { x = 928 y = %d }' % (133+60*int(key[-1])), line)
            return re.sub(r'maxWidth = \d+ maxHeight = \d+', 'maxWidth = 194 maxHeight = 40', line)
        if key.endswith('name'):
            return re.sub(r'maxWidth = \d+ maxHeight = \d+', 'maxWidth = 156 maxHeight = 29', line)
        if key.endswith('by'):
            return re.sub(r'x = \d+', 'x = 448', line)
        return re.sub(r'maxWidth = \d+', 'maxWidth = 106', line.replace('x = 936', 'x = 928'))
    return re.sub(r'instantTextBoxType = \{ name = "gir4_(heat[012]|p\d+(?:name|by)|who[01]|bio[01])".*', resize, gui)


def resource(name, data):
    if not name.startswith("galaxyinternet/"):
        return data
    path = name.split("/", 1)[1]
    if path == "events/gi_news.txt":
        return data + b"\n" + (HERE / "war.txt").read_bytes()
    if path == "common/on_actions/contact.txt":
        return data + b"\non_war_beginning = { events = { gi_news.2 } }\n"
    if path == "mis/controls.txt":
        return data.rstrip() + b"\n" + b"".join(
            f"gir4_heat{i}=local.hot{i}\n".encode() for i in range(3))
    if path == "interface/gir4.gui":
        return feed_layout(data.decode()).encode()
    if path == "events/gir4.txt":
        data = data.replace(b'name = gir4_hot1 custom_gui = "gir4_open_', b'name = gir4_market custom_gui = "gir4_open_')
        # The old second and third buttons linked to unrelated pages.
        def route(m):
            block = m[0]
            news = re.search(r'name = gir4_hot0 .*?id = (gir4\.\d+)', block)
            if not news:
                return block
            return re.sub(r'(name = gir4_hot[12] .*?id = )gir4\.\d+', lambda a:a[1]+news[1], block)
        return re.sub(r'country_event = \{\s+id = gir4\.\d+\n.*?\n\}', route, data.decode(), flags=re.S).encode()
    if path == "localisation/simp_chinese/gir4_l_simp_chinese.yml":
        labels = {'hot':'银河动态', 'newstitle':'银河新闻　今日简报',
                  'r4reply0':'快讯取自本国政策或宣战通报。', 'newstext':'暂无本局通报。'}
        for i in range(3):
            labels[f'hot{i}'] = labels[f'heat{i}'] = ' '
        for i in range(2):
            labels[f'p{i}time'] = '§L角色动态§!'
            for field in ('like','reply','share'):
                labels[f'p{i}{field}'] = ' '
            labels[f'r{i}meta'] = '§L角色动态§!'
            labels[f'r{i}header'] = '§E关于这条动态§!'
            labels[f'r{i}reply0'] = '居民以个人身份发言，观点为虚构创作。'
            labels[f'r{i}reply1'] = '本局事件请查阅银河新闻。'
        return re.sub(r'(gir4_(\w+):0 )"[^"\n]*"', lambda m:
                      m[1]+'"'+labels[m[2]]+'"' if m[2] in labels else m[0], data.decode()).encode()
    return data


def peer(text):
    def insert(anchor, replacement):
        nonlocal text
        if text.count(anchor) != 1:
            raise ValueError('expected R3 peer at ' + anchor)
        text = text.replace(anchor, replacement)
    insert('def run(box,stop):', (HERE/'voices.py').read_text('utf8') + '''

class LocalDesk(Desk):
    def __init__(self, box):
        super().__init__(box)
        self.history = []
        self.cards = bulletin([])
        self.routes = {}

    def poll(self, nonce, channel):
        if self.current:
            return super().poll(nonce, channel)
        return dict(type='mis.text.response', request_id=nonce, channel=channel,
                    lines=['暂无本局通报。', '新消息将自动刊登。'])

    def read_changes(self):
        for fact in facts(self.box, self.country):
            self.history.append(fact)
            del self.history[:-3]
        if not self.history or self.history[-1] == self.policy:
            return self.history[-1:]
        self.cards = bulletin(self.history)
        return self.history[-1:]

    def edition(self, nonce, items):
        if items and items[0]['kind'] == 'war':
            self.policy = items[0]
            self.result = self.story = None
            return [voices(self.policy)['flash'], '银河通讯社 · 快讯']
        return super().edition(nonce, items)


def run(box,stop):''')
    insert('    desk = Desk(box)', '''    desk = LocalDesk(box)
    feeds.update({key:(0,None) for key in desk.cards})''')
    insert('        update = desk.tick()', '''        update = desk.tick()
        if update and update['stage'] == 'flash':
            for key, lines in desk.cards.items():
                if key in desk.routes:
                    publish(box, desk.routes[key], key, lines)''')
    insert('                msg=generate(nonce,ch)', '''                if ch in desk.cards:
                    msg = dict(type="mis.text.response", request_id=nonce, channel=ch, lines=desk.cards[ch])
                else:
                    msg=generate(nonce,ch)''')
    sent = '            tmp.rename(out)'
    insert(sent, sent + '''
            if ch in ('lin.departure','shen.watch') or ch in desk.cards:
                if ch not in desk.routes or nonce[16:] > desk.routes[ch][16:]:
                    desk.routes[ch] = nonce''')
    compile(text, 'responder.py', 'exec')
    return text
