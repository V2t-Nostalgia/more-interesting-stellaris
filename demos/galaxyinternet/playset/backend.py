# SPDX-License-Identifier: MIT
"""Local presentation peer. Use a fresh, private inbox per game."""
import argparse, json, os, re, stat, sys, threading, time
from pathlib import Path

def log(*args, **kwargs):
    try:
        print(*args, **kwargs)
    except OSError:
        pass  # A full log volume must not stop other channels.


def skipped(path, error):
    if isinstance(error, OSError):
        reason = f"cannot access {error.filename!r}, errno {error.errno}"
        if getattr(error, 'winerror', None):
            reason += f", Windows error {error.winerror}"
    else:
        reason = " ".join(str(error).splitlines())
    log(f"Local news: skipped {path.name} ({type(error).__name__}: {reason})",
        file=sys.stderr, flush=True)


def encode(obj):
    return (json.dumps(obj,ensure_ascii=False,separators=(',',':'))+'\n').encode()

def request_fields(pairs):
    fields = dict(pairs)
    if len(fields) != len(pairs):
        raise ValueError("ambiguous request fields")
    return fields


def parse(path):
    meta = path.lstat()
    if not stat.S_ISREG(meta.st_mode) or meta.st_nlink != 1:
        raise ValueError("unexpected request file")
    req = json.loads(path.read_bytes(), object_pairs_hook=request_fields)
    nonce = path.stem
    ch = req['channel']
    if not re.fullmatch('[0-9a-f]{32}', nonce) or not re.fullmatch('[a-z0-9_.-]+', ch):
        raise ValueError("invalid request fields")
    if req != dict(type="mis.text.request", request_id=nonce, channel=ch):
        raise ValueError("request does not match envelope")
    return nonce, ch


COPY = {
    "attack_allowed": ("攻击性", "允许攻击未知目标。"),
    "cautious": ("谨慎", "首次接触防御提高 2 点。"),
    "proactive": ("积极", "首次接触速度提高 10%。"),
}

english = False
EN_COPY = {
    "cautious": ("Cautious", "First Contact Defense +2."),
    "proactive": ("Proactive", "First Contact Speed +10%."),
    "attack_allowed": ("Aggressive", "Attacks on unknown targets allowed."),
}


def use_english(log_path):
    # R28 passes a path under <userdir>/logs. Only presentation uses settings.
    if log_path is None:
        return False
    try:
        settings = (log_path.parent.parent / "settings.txt").read_bytes()
    except OSError:
        return False
    language = re.search(rb'(?m)^\s*language\s*=\s*"?([a-z_]+)', settings)
    return bool(language and language[1] != b'l_simp_chinese')


def headline(value):
    if english:
        return "First Contact Protocol - " + EN_COPY[value][0]
    return "本国首次接触协议改为" + COPY[value][0] + "。"


def empty_news():
    if english:
        return ["No domestic news yet.", "Updates appear automatically."]
    return ["暂无本局通报。", "新消息将自动刊登。"]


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

english_posts = {
    "shen.watch": cycle([
        ("Off duty. A patrol boat brought us seeds.", "I'll plant the first one by the bridge window tomorrow."),
        ("The first seed has sprouted.", "The night shift named it Wednesday."),
    ]),
    "lin.departure": cycle([
        ("Made it! Mom met me with her yellow umbrella.", "In the rain, the station lights looked like a river."),
        ("Home at last. The umbrella is still dripping by the door.", "I can smell sweet osmanthus from the kitchen."),
    ]),
}


def generate(nonce,ch):
    a,b=next(english_posts[ch] if english else feeds[ch][1])
    return dict(type="mis.text.response",request_id=nonce,channel=ch,
                lines=[a,b])

# SPDX-License-Identifier: MIT
"""Publish an edition for a text request already accepted by this site's peer."""
import json, os, re, tempfile
from pathlib import Path

def publish(box, nonce, channel, lines, suffix=".latest"):
    try:
        write_update(box, nonce, channel, lines, suffix)
    except PermissionError:
        # Windows can deny replacement while the page is reading the target.
        return False
    except (OSError, ValueError, KeyError, TypeError, RecursionError) as error:
        skipped(box / (nonce + suffix), error)
    return True


def write_update(box, nonce, channel, lines, suffix=".latest"):
    if not re.fullmatch('[0-9a-f]{32}', nonce):
        raise ValueError('route')
    if not isinstance(lines,list) or not 1 <= len(lines) <= 2:
        raise ValueError('lines')
    for line in lines:
        if not isinstance(line,str) or not line.strip() or any(
                ord(c)<32 or ord(c)==127 or c in '"\\[]§$'+'{}|' for c in line):
            raise ValueError('line')
    box=Path(box)
    path = box / (nonce + '.request')
    if parse(path) != (nonce, channel):
        raise ValueError("changed request")
    reply = dict(type='mis.text.response', request_id=nonce, channel=channel, lines=lines)
    with tempfile.NamedTemporaryFile(dir=box,delete=False) as f:
        tmp=Path(f.name)
        f.write(encode(reply))
    try:
        os.replace(tmp,box/(nonce+suffix))
    finally:
        tmp.unlink(missing_ok=True)

# SPDX-License-Identifier: MIT
"""Included by enable.py in the trusted joint peer (facts and report live there)."""
import secrets
from queue import Empty, Queue

def exchange(request):
    fact, = request["facts"]
    _, detail = (EN_COPY if english else COPY)[fact["value"]]
    return dict(session=request["session"], request=request["request"],
                lines=[headline(fact["value"]), detail])


def checked(request, reply):
    if not isinstance(reply, dict) or set(reply) != {'session', 'request', 'lines'}:
        raise ValueError('shape')
    if any(request[k] != reply[k] for k in ('session', 'request')):
        raise ValueError('stale')
    lines = reply['lines']
    if not isinstance(lines, list) or len(lines) != 2 or not all(
        isinstance(s, str) and s.strip() and re.fullmatch(
            r'[\u4e00-\u9fff0-9A-Za-z ，。！？、：《》“”‘’（）·％%+.-]+', s)
        for s in lines
    ):
        raise ValueError('plain text')
    fact = request['facts'][0]
    if lines[0] != headline(fact['value']):
        raise ValueError('policy')
    return lines


class Desk:
    """Only the mailbox loop owns the current edition. Workers own no files."""

    def __init__(self, box):
        self.country = args.country
        self.box = box
        self.session = secrets.token_hex(16)
        self.current = None
        self.items = []
        self.policy = None
        self.result = None
        self.story = None
        self.slots = threading.BoundedSemaphore(2)

    def write(self, request, result):
        try:
            result.put(checked(request, exchange(request)))
        except (OSError, ValueError, RecursionError) as error:
            log('news fallback', type(error).__name__, file=sys.stderr, flush=True)
        finally:
            self.slots.release()

    def edition(self, nonce, items):
        if not items:
            return empty_news()
        policy = items[0]
        if policy != self.policy:
            # Retire the entire queue. A late writer can only reach its old queue.
            self.policy = policy
            self.result = self.story = None
        if self.result is None and self.slots.acquire(False):
            self.result = Queue(1)
            request = dict(session=self.session, request=nonce, facts=[policy])
            log(json.dumps(request), flush=True)
            threading.Thread(target=self.write, args=(request, self.result), daemon=True).start()
        elif self.result is not None and self.story is None:
            try:
                self.story = self.result.get_nowait()
            except Empty:
                pass
        if self.story:
            return self.story
        return ['News flash' if english else '银河通讯社 · 快讯', headline(policy['value'])]

    def tick(self):
        """Call from the joint loop even when there are no visible controls."""
        try:
            self.items = self.read_changes()
        except OSError as error:
            skipped(self.box, error)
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
        lines = self.current['lines'] if self.current else empty_news()
        return dict(type='mis.text.response', request_id=nonce, channel=channel, lines=lines)


# SPDX-License-Identifier: MIT
"""Copy for a single verified domestic event. No audience telemetry."""
def voices(fact):
    if english:
        topic, lin, shen = {
            "cautious": ("Cautious contact", "Are they still listening?", "Listen before replying."),
            "proactive": ("Proactive contact", "Can we send a photo of Earth?", "Keep our coordinates private."),
            "attack_allowed": ("Aggressive contact", "Who is on that ship?", "Identify targets before firing."),
            "declared": ("War declared", "Will my family get home?", "Protect the trade routes."),
        }[fact["value"]]
        flash = "Our nation has declared war." if fact["value"] == "declared" else headline(fact["value"])
        return dict(hot=topic, flash=flash, lin=lin, shen=shen)
    topic, flash, lin, shen = {
        "cautious": ("首次接触转谨慎", "本国改用谨慎首次接触协议。",
                     "改成谨慎接触了。等我们想好开场白，对面还在听吗？",
                     "谨慎点好。先听清对方说什么，再让船员回话。"),
        "proactive": ("首次接触转积极", "本国改用积极首次接触协议。",
                      "终于能主动打招呼了！第一封信能捎张地球的照片吗？",
                      "主动接触我没意见。谁来告诉前哨，哪些坐标不能发？"),
        "attack_allowed": ("首次接触允许攻击", "本国允许攻击未知目标。", "碰到陌生舰船，还是先看清楚吧。", "开火前先确认目标。"),
        "declared": ("本国对外宣战", "本国已向他国宣战。",
                     "宣战了。我只想知道，跑远航的家人还能按时回来吗？",
                     "我支持这次宣战。希望舰队先把民船的航路护好。"),
    }[fact["value"]]
    return dict(hot=topic, flash=flash, lin=lin, shen=shen)

def facts(box, country):
    # The file name is the complete message. Numeric order is event order.
    if country is None:
        return
    for path in sorted(box.glob(f"gi-{country}-*.fact")):
        match = re.fullmatch(r"gi-([0-9]+)-([0-9]+)-(\w+)\.fact", path.name)
        if not match or int(match[1]) != country:
            continue
        value = match[3]
        if value == 'declared':
            source, kind = 'on_war_beginning', 'war'
        elif value in COPY:
            source, kind = 'on_policy_changed', 'first_contact_protocol'
        else:
            continue
        path.unlink()
        yield dict(id=int(match[2]), country=country, source=source, kind=kind, value=value)


def bulletin(history):
    cards = {}
    for i in range(3):
        lines = [('No topics yet' if english else '暂无本局话题') if not i else '-']
        if i < len(history):
            item = history[-1-i]
            lines = [voices(item)['hot']]
        cards[f'local.hot{i}'] = lines
    if history:
        copy = voices(history[-1])
        for channel, key in [('lin.departure', 'lin'), ('shen.watch', 'shen')]:
            cards[channel] = [copy[key]]
    return cards


class LocalDesk(Desk):
    def __init__(self, box):
        super().__init__(box)
        self.history = []
        self.cards = bulletin([])
        self.routes = {}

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
            return [voices(self.policy)['flash'], 'News flash' if english else '银河通讯社 · 快讯']
        return super().edition(nonce, items)


def reassign(box, desk, news_nonce, outbox, country, start):
    # Never reuse a route for another audience, even for its first edition.
    if news_nonce:
        desk.routes['news.contact'] = news_nonce
    for key, nonce in desk.routes.items():
        outbox[nonce] = (key, ['retired'], '.audience')
    if country != desk.country:
        try:
            for _ in facts(box, desk.country):
                pass
        except OSError as error:
            skipped(box, error)
    args.country = country
    return LocalDesk(box)


changes = Queue()


def run(box,stop,prior=None):
    box=box.absolute()
    if not box.is_dir() or box.resolve()!=box:
        raise ValueError("expected a private local inbox")
    desk = LocalDesk(box)
    feeds.update({key:(0,None) for key in desk.cards})
    news_nonce = None
    # Keep only the latest write per route. Retirement supersedes any
    # blocked push and survives further audience changes until published.
    outbox = {}
    pending={}
    rejected=set()
    if prior is not None:
        import msvcrt
        with os.fdopen(msvcrt.open_osfhandle(prior, os.O_RDONLY), 'rb') as snapshot:
            snapshot.seek(0)
            rejected.update(box / (line.strip().decode('ascii') + '.request') for line in snapshot)
    while not stop.wait(.04):
        while not changes.empty():
            pending.clear()
            desk = reassign(box, desk, news_nonce, outbox, *changes.get_nowait())
            news_nonce = None
        update = desk.tick()
        if stop.is_set() or not changes.empty():
            continue
        if update and update['stage'] == 'flash':
            for key, lines in desk.cards.items():
                if key in desk.routes:
                    outbox[desk.routes[key]] = (key, lines, '.latest')
        if update:
            log(json.dumps(dict(source='local-template', edition=update, subscription=news_nonce,
                                  at=time.perf_counter_ns()), ensure_ascii=False), flush=True)
            if news_nonce:
                outbox[news_nonce] = (update['channel'], update['lines'], '.latest')

        for route, (key, lines, suffix) in list(outbox.items()):
            if suffix == '.latest':
                current = news_nonce if key == 'news.contact' else desk.routes.get(key)
                if route != current:
                    del outbox[route]
                    continue
            if publish(box, route, key, lines, suffix):
                del outbox[route]

        for p in box.glob("*.request"):
            if stop.is_set():
                return
            if p in pending or p in rejected:
                continue
            try:
                if p.with_suffix('.sent').exists():
                    continue
                nonce, ch = parse(p)
                if ch not in feeds:
                    raise ValueError(f"unknown channel {ch}")
                pending[p] = (time.monotonic_ns(), nonce, ch)
            except (OSError, ValueError, KeyError, TypeError, RecursionError) as error:
                rejected.add(p)
                skipped(p, error)
        for p,(received,nonce,ch) in list(pending.items()):
            if stop.is_set():
                return
            if time.monotonic_ns()-received < feeds[ch][0]*1e9:continue
            del pending[p]
            out=p.with_suffix('.sent')
            try:
                if parse(p)!=(nonce,ch):raise ValueError("changed request")
                if ch=="news.contact":
                    msg = desk.poll(nonce, ch)
                elif ch in desk.cards:
                    msg = dict(type="mis.text.response", request_id=nonce, channel=ch, lines=desk.cards[ch])
                else:
                    msg=generate(nonce,ch)
                if desk.country is not None:
                    write_update(box, nonce, ch, [str(desk.country)], '.audience')
                tmp=p.with_suffix(".pending")
                with tmp.open('xb') as f:f.write(encode(msg))
                if out.exists():raise FileExistsError(out)
                tmp.rename(out)
            except (OSError, ValueError, KeyError, TypeError, RecursionError) as error:
                rejected.add(p)
                skipped(p, error)
                continue
            if ch == 'news.contact':
                if news_nonce is None or nonce[16:] > news_nonce[16:]:
                    news_nonce = nonce
            elif ch in ('lin.departure', 'shen.watch') or ch in desk.cards:
                if ch not in desk.routes or nonce[16:] > desk.routes[ch][16:]:
                    desk.routes[ch] = nonce
            log(json.dumps(dict(pid=os.getpid(),received=received,published=time.monotonic_ns(),
                             id=nonce,channel=ch,lines=msg["lines"]),ensure_ascii=False),flush=True)

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument('inbox',type=Path)
    ap.add_argument('--until-eof',action='store_true')
    ap.add_argument('--log',type=Path)  # R28 station path locates settings only
    ap.add_argument('--country',type=int)
    ap.add_argument('--start',type=int)
    ap.add_argument('--prior',type=int)
    args=ap.parse_args()
    english = use_english(args.log)
    stop=threading.Event()
    if args.until_eof:
        def watch():
            try:
                for line in sys.stdin.buffer:
                    try:
                        country, start = map(int, line.split())
                    except ValueError as error:
                        skipped(Path("audience"), error)
                        continue
                    changes.put((country, start))
            finally:
                stop.set()
        threading.Thread(target=watch,daemon=True).start()
    try:run(args.inbox,stop,args.prior)
    except KeyboardInterrupt:pass
