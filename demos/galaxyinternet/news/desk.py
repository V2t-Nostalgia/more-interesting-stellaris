# SPDX-License-Identifier: MIT
"""Included by enable.py in the trusted joint peer (ROW and report live there)."""
import http.client
import secrets
from queue import Empty, Queue

OPENED = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"common/decisions/gi_open\.txt line: [0-9]+\. GI_LOCAL_OPEN\r?\n"
)


def facts(log):
    if not log.is_file() or log.resolve() != log:
        return []
    items = []
    with log.open('rb') as stream:
        for index, row in enumerate(stream, 1):
            match = ROW.fullmatch(row)
            if match:
                items = [dict(id=index, date=match[1].decode(), source='on_policy_changed',
                              kind='first_contact_protocol', value=match[2].decode())]
            elif len(items) == 1 and (opened := OPENED.fullmatch(row)):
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
        conn.sock.settimeout(2.8)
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
    def __init__(self, box):
        self.log = box.parents[2] / 'userdir/logs/game.log'
        self.session = secrets.token_hex(16)
        self.jobs = {}
        self.slot = threading.BoundedSemaphore()

    def write(self, nonce, result):
        fallback = report(None)
        try:
            items = facts(self.log)
            if not items:
                return
            item = items[0]
            fallback = report((item['value'] + ' ' + item['date'] + '\n').encode())
            request = dict(session=self.session, request=nonce, facts=items)
            print(json.dumps(request), flush=True)
            try:
                lines = checked(request, exchange(request))
            except (OSError, ValueError, http.client.HTTPException, RecursionError) as error:
                print('news fallback', type(error).__name__, file=sys.stderr, flush=True)
                lines = fallback
            fallback = report(None)
            if facts(self.log) == items:
                fallback = lines
        except (OSError, ValueError) as error:
            print('news fallback', type(error).__name__, file=sys.stderr, flush=True)
        finally:
            result.put(fallback)
            self.slot.release()

    def poll(self, nonce, channel):
        if nonce not in self.jobs:
            result = Queue(1)
            self.jobs[nonce] = time.monotonic() + 3.5, result
            if self.slot.acquire(False):
                threading.Thread(target=self.write, args=(nonce, result), daemon=True).start()
            else:
                result.put(['银河新闻正在核对通报。', '请稍后刷新本页。'])
        end, result = self.jobs[nonce]
        try:
            lines = result.get_nowait() if time.monotonic() < end else ['银河新闻未能及时取得新稿。', '请稍后刷新本页。']
        except Empty:
            return None
        del self.jobs[nonce]
        return dict(type='mis.text.response', request_id=nonce, channel=channel, lines=lines)
