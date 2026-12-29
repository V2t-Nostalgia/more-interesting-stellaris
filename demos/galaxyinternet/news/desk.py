# SPDX-License-Identifier: MIT
"""Included by enable.py in the trusted joint peer (ROW and report live there)."""
import http.client
import secrets
from queue import Empty, Queue

OPENED = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"common/decisions/gi_open\.txt line: [0-9]+\. GI_LOCAL_OPEN country=([0-9a-f]{8})\r?\n"
)


def facts(log, country):
    if not log.is_file() or log.resolve() != log:
        return []
    items = []
    with log.open('rb') as stream:
        for index, row in enumerate(stream, 1):
            match = ROW.fullmatch(row)
            if domestic(match, country):
                items = [dict(id=index, date=match[1].decode(), source='on_policy_changed',
                              kind='first_contact_protocol', value=match[2].decode())]
            elif len(items) == 1 and domestic(opened := OPENED.fullmatch(row), country):
                items.append(dict(id=index, date=opened[1].decode(), source='gi_open_network',
                                  kind='owned_planet_decision', value='open'))
    for item in items:
        y, m, d = map(int, item['date'].split('.'))
        if not (1 <= m <= 12 and 1 <= d <= 30):
            raise ValueError('date')
    return items


def exchange(request):
    conn = http.client.HTTPConnection('127.0.0.1', 18748, timeout=.4)
    try:
        conn.connect()
        conn.sock.settimeout(None)  # The mailbox never waits for this socket.
        conn.request('POST', '/v1/news', encode(request), {'Content-Type': 'application/json'})
        with conn.getresponse() as response:
            if response.status != 200:
                raise ValueError('status')
            raw = response.read(1025)
            if len(raw) > 1024:
                raise ValueError('oversized')
            return json.loads(raw.decode())
    finally:
        conn.close()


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
        self.log = box.parents[2] / 'userdir/logs/game.log'
        self.session = secrets.token_hex(16)
        self.current = None
        self.seen_size = None
        self.items = []
        self.policy = None
        self.result = None
        self.story = None
        self.slots = threading.BoundedSemaphore(2)

    def write(self, request, result):
        try:
            result.put(checked(request, exchange(request)))
        except (OSError, ValueError, http.client.HTTPException, RecursionError) as error:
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
                self.items = facts(self.log, self.country)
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
