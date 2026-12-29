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

ROW = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"events/gi_news\.txt line: [0-9]+\. GI_NEWS (cautious|proactive) country=([0-9a-f]{8})\r?\n"
)

def domestic(match, country):
    return (match is not None and type(country) is int and 0 <= country < 0xffffffff
            and int(match.groups()[-1], 16) == country)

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

from itertools import cycle
# channel -> (simulated delay in seconds, independent editorial rotation)
feeds={
    "news.contact": (0,None),
    "shen.watch": (0, cycle([
        ("刚交班。巡逻艇捎回一袋种子。","明早在舰桥窗边种下第一颗。"),
        ("第一颗已经发芽了。","轮值的同事给它起名叫星期三。"),
    ])),
    "lin.departure": (0, cycle([
        ("到站啦，妈妈撑着黄伞来接我。","雨水把车站的灯揉成一条小河。"),
        ("回家了，黄伞还在门口滴水。","厨房里已经飘出桂花的香味。"),
    ])),
}
def generate(nonce,ch):
    a,b=next(feeds[ch][1])
    return dict(type="mis.text.response",request_id=nonce,channel=ch,
                lines=[a,b])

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

# SPDX-License-Identifier: MIT
"""Included by enable.py in the trusted joint peer (ROW and report live there)."""
import secrets
from queue import Empty, Queue

def exchange(request):
    fact, = request["facts"]
    y, m, d = map(int, fact["date"].split("."))
    title, detail = COPY[fact["value"]]
    return dict(session=request["session"], request=request["request"],
                lines=[f"{y}年{m}月{d}日 首次接触协议改为{title}。", detail])


def checked(request, reply):
    if not isinstance(reply, dict) or set(reply) != {'session', 'request', 'lines'}:
        raise ValueError('shape')
    if any(request[k] != reply[k] for k in ('session', 'request')):
        raise ValueError('stale')
    lines = reply['lines']
    if not isinstance(lines, list) or len(lines) != 2 or not all(
        isinstance(s, str) and s.strip() and re.fullmatch(
            r'[\u4e00-\u9fff0-9A-Za-z ，。！？、：《》“”‘’（）·％%+.-]{1,32}', s)
        for s in lines
    ):
        raise ValueError('plain text')
    fact = request['facts'][0]
    title = COPY[fact['value']][0]
    other = '积极' if title == '谨慎' else '谨慎'
    y, m, d = map(int, fact['date'].split('.'))
    text = ''.join(lines)
    if f'{y}年{m}月{d}日' not in text or '首次接触' not in text or title not in text or other in text:
        raise ValueError('policy')
    return lines


class Desk:
    """Only the mailbox loop owns the current edition. Workers own no files."""

    def __init__(self, box):
        self.country = args.country
        self.log = args.log.absolute()
        self.session = secrets.token_hex(16)
        self.current = None
        self.seen_size = None
        self.start = args.start
        if self.start is None:
            self.start = self.log.stat().st_size if self.log.is_file() else 0
        self.items = []
        self.policy = None
        self.result = None
        self.story = None
        self.slots = threading.BoundedSemaphore(2)

    def write(self, request, result):
        try:
            result.put(checked(request, exchange(request)))
        except (OSError, ValueError, RecursionError) as error:
            print('news fallback', type(error).__name__, file=sys.stderr, flush=True)
        finally:
            self.slots.release()

    def edition(self, nonce, items):
        if not items:
            return report(None)
        policy = items[0]
        if policy != self.policy:
            # Retire the entire queue. A late writer can only reach its old queue.
            self.policy = policy
            self.result = self.story = None
        if self.result is None and self.slots.acquire(False):
            self.result = Queue(1)
            request = dict(session=self.session, request=nonce, facts=[policy])
            print(json.dumps(request), flush=True)
            threading.Thread(target=self.write, args=(request, self.result), daemon=True).start()
        elif self.result is not None and self.story is None:
            try:
                self.story = self.result.get_nowait()
            except Empty:
                pass
        if self.story:
            return self.story
        y, m, d = map(int, policy['date'].split('.'))
        title = COPY[policy['value']][0]
        return [f'快讯  {y}年{m}月{d}日', f'本国首次接触协议改为{title}。']

    def tick(self):
        """Call from the joint loop even when there are no visible controls."""
        try:
            size = self.log.stat().st_size
            if size != self.seen_size:
                self.items = self.read_changes()
                self.seen_size = size
        except (OSError, ValueError):
            return None
        if not self.items:
            return None
        lines = self.edition(secrets.token_hex(16), self.items)
        stage = 'story' if self.story else 'flash'
        update = dict(session=self.session, fact=self.policy, stage=stage,
                      channel='news.contact', lines=lines)
        if update == self.current:
            return None
        self.current = update
        return update

    def poll(self, nonce, channel):
        lines = self.current['lines'] if self.current else ['暂无本国政策变更通报。', '新消息将自动刊登。']
        return dict(type='mis.text.response', request_id=nonce, channel=channel, lines=lines)


# SPDX-License-Identifier: MIT
"""Copy for a single verified domestic event. No audience telemetry."""
def voices(fact):
    topic, flash, lin, shen = {
        "cautious": ("首次接触转谨慎", "本国改用谨慎首次接触协议。",
                     "改成谨慎接触了。等我们想好开场白，对面还在听吗？",
                     "谨慎点好。先听清对方说什么，再让船员回话。"),
        "proactive": ("首次接触转积极", "本国改用积极首次接触协议。",
                      "终于能主动打招呼了！第一封信能捎张地球的照片吗？",
                      "主动接触我没意见。谁来告诉前哨，哪些坐标不能发？"),
        "declared": ("本国对外宣战", "本国已向他国宣战。",
                     "宣战了。我只想知道，跑远航的家人还能按时回来吗？",
                     "我支持这次宣战。希望舰队先把民船的航路护好。"),
    }[fact["value"]]
    return dict(hot=topic, flash=fact["date"] + " " + flash, lin=lin, shen=shen)

import re

DECLARATION = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"events/gi_news\.txt line: [0-9]+\. GI_NEWS declared country=([0-9a-f]{8})\r?\n"
)


def events(stream, policy_row, country):
    for index, row in enumerate(stream, 1):
        if match := policy_row.fullmatch(row):
            source, kind, value = 'on_policy_changed', 'first_contact_protocol', match[2].decode()
        elif match := DECLARATION.fullmatch(row):
            source, kind, value = 'on_war_beginning', 'war', 'declared'
        else:
            continue
        if not domestic(match, country):
            continue
        date = match[1].decode()
        _, m, d = map(int, date.split('.'))
        if 1 <= m <= 12 and 1 <= d <= 30:
            yield dict(id=index, date=date, source=source, kind=kind, value=value)


def bulletin(history):
    cards = {}
    for i in range(3):
        lines = ['暂无本局话题' if not i else '—']
        if i < len(history):
            item = history[-1-i]
            lines = [voices(item)['hot'], item['date']]
        cards[f'local.hot{i}'] = lines
    if history:
        copy = voices(history[-1])
        for channel, key in [('lin.departure', 'lin'), ('shen.watch', 'shen')]:
            cards[channel] = [copy[key]]
    return cards


class LocalDesk(Desk):
    def __init__(self, box):
        super().__init__(box)
        self.cards = bulletin([])
        self.routes = {}

    def poll(self, nonce, channel):
        if self.current:
            return super().poll(nonce, channel)
        return dict(type='mis.text.response', request_id=nonce, channel=channel,
                    lines=['暂无本局通报。', '新消息将自动刊登。'])

    def read_changes(self):
        if not self.log.is_file() or self.log.resolve() != self.log:
            return []
        from collections import deque
        with self.log.open("rb") as stream:
            if os.fstat(stream.fileno()).st_size < self.start:
                self.start = 0
            stream.seek(self.start)
            history = list(deque(events(stream, ROW, self.country), maxlen=3))
        self.cards = bulletin(history)
        return history[-1:]

    def edition(self, nonce, items):
        if items and items[0]['kind'] == 'war':
            self.policy = items[0]
            self.result = self.story = None
            return [voices(self.policy)['flash'], '银河通讯社 · 快讯']
        return super().edition(nonce, items)


def reassign(box, desk, news_nonce, country, start):
    # Keep the existing subscriptions. Replace their visible text and discard
    # the entire old queue so late workers can never update the new desk.
    args.country, args.start = country, start
    fresh = LocalDesk(box)
    fresh.routes = desk.routes.copy()
    if news_nonce:
        publish(box, news_nonce, 'news.contact', fresh.poll(news_nonce, 'news.contact')['lines'])
    for key, nonce in fresh.routes.items():
        publish(box, nonce, key, fresh.cards.get(key, ['暂无本局动态。']))
    return fresh


changes = Queue()


def run(box,stop):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    desk = LocalDesk(box)
    feeds.update({key:(0,None) for key in desk.cards})
    news_nonce = None
    pending={}
    while not stop.wait(.04):
        while not changes.empty():
            pending.clear()
            desk = reassign(box, desk, news_nonce, *changes.get_nowait())
        update = desk.tick()
        if stop.is_set() or not changes.empty():
            continue
        if update and update['stage'] == 'flash':
            for key, lines in desk.cards.items():
                if key in desk.routes:
                    publish(box, desk.routes[key], key, lines)
        if update:
            print(json.dumps(dict(source='local-template', edition=update, subscription=news_nonce,
                                  at=time.perf_counter_ns()), ensure_ascii=False), flush=True)
            if news_nonce:
                publish(box, news_nonce, update['channel'], update['lines'])

        for p in box.glob("*.request"):
            out=p.with_suffix('.sent')
            if out.exists() or p in pending:continue
            try:
                nonce,ch=parse(p)
            except (OSError, ValueError, KeyError, TypeError):
                continue
            if ch not in feeds:
                continue
            received=time.monotonic_ns()
            pending[p]=(received,nonce,ch)
        for p,(received,nonce,ch) in list(pending.items()):
            if time.monotonic_ns()-received < feeds[ch][0]*1e9:continue
            out=p.with_suffix('.sent')
            if parse(p)!=(nonce,ch):raise ValueError("changed request")
            if ch=="news.contact":
                news_nonce = nonce
                msg = desk.poll(nonce, ch)
            else:
                if ch in ('lin.departure','shen.watch') or ch in desk.cards:
                    desk.routes[ch] = nonce
                if ch in desk.cards:
                    msg = dict(type="mis.text.response", request_id=nonce, channel=ch, lines=desk.cards[ch])
                else:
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
    ap.add_argument('--log',type=Path,required=True)
    ap.add_argument('--country',type=int)
    ap.add_argument('--start',type=int)
    args=ap.parse_args()
    stop=threading.Event()
    if args.until_eof:
        def watch():
            try:
                for line in sys.stdin.buffer:
                    country, start = map(int, line.split())
                    changes.put((country, start))
            finally:
                stop.set()
        threading.Thread(target=watch,daemon=True).start()
    try:run(args.inbox,stop)
    except KeyboardInterrupt:pass
