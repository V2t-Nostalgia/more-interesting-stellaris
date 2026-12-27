# SPDX-License-Identifier: MIT
"""Loopback-only service. No mailbox, game files or game commands."""
import argparse
import http.client
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
import sys
import threading
import time

PROMPT = """你是银河通讯社记者。用两行简体中文报道本国的首次接触政策。
第一行以不补零的年月日开头，使用“首次接触协议”和本次选择的中文名称。
第二行报道一项新信息：政策生效后十年内不能再次调整此项政策。不要提及游戏、界面或提示框。
第二行要写出“十年”，不要重复第一行，不得虚构实际接触、国名、动机或后果。
每行不超过32个字。只用汉字、数字、空格及中文逗号句号，不用标题、引号、换行标记或代码块。
只返回JSON对象，唯一键lines，值为两个字符串的数组。"""


def render(data, model, style, chat_port=None):
    fact = data['facts'][0]
    y, m, d = map(int, fact['date'].split('.'))
    title = {'cautious': '谨慎', 'proactive': '积极'}[fact['value']]
    if model == 'fixture':
        ref = data['request'][:6]
        if style == 'brief':
            return [f'{y}年{m}月{d}日 本国改用{title}首次接触协议。', f'银河新闻快报 第{ref}号']
        return [f'{y}年{m}月{d}日 外交电讯 {ref}',
                f'本国首次接触协议已改为“{title}”。']
    if fact['kind'] != 'first_contact_protocol':
        raise ValueError('unsupported topic')
    prompt = json.dumps(dict(date=f'{y}年{m}月{d}日', first_contact_protocol=title),
                        ensure_ascii=False)
    system = PROMPT + '\n文风为' + style
    if chat_port is None:
        path = '/api/generate'
        params = dict(model=model, stream=False, format='json', system=system, prompt=prompt)
    else:
        path = '/v1/chat/completions'
        params = dict(model=model, stream=False, max_tokens=1200, messages=[
            dict(role='system', content=system), dict(role='user', content=prompt)])
    conn = http.client.HTTPConnection('127.0.0.1', chat_port or 11434, timeout=.4)
    try:
        conn.connect()
        conn.sock.settimeout(None)
        conn.request('POST', path, json.dumps(params).encode(),
                     {'Content-Type': 'application/json'})
        r = conn.getresponse()
        if r.status != 200:
            raise ValueError('model unavailable')
        body = json.loads(r.read(16384))
        content = (body['response'] if chat_port is None
                   else body['choices'][0]['message']['content'])
        lines = json.loads(content)['lines']
        if len(lines) != 2 or '十年' not in lines[1]:
            raise ValueError('missing policy context')
        return lines
    finally:
        conn.close()


class Service(BaseHTTPRequestHandler):
    def do_POST(self):
        self.connection.settimeout(4)
        try:
            n = int(self.headers.get('Content-Length', 0))
            if self.path != '/v1/news' or not 0 < n <= 2048 or self.headers.get('Origin'):
                return self.send_error(400)
            data = json.loads(self.rfile.read(n))
            start = time.perf_counter_ns()
            print(json.dumps(dict(pid=os.getpid(), started=start, request=data['request'])), flush=True)
            if args.model == 'fixture':
                time.sleep(args.delay)
            response = dict(session=data['session'], request=data['request'],
                            lines=render(data, args.model, args.style, args.chat_port))
            body = json.dumps(response, ensure_ascii=False).encode()
            print(json.dumps(dict(pid=os.getpid(), model=args.model, finished=time.perf_counter_ns(), input=data, output=response),
                             ensure_ascii=False), flush=True)
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        except Exception:
            self.send_error(502)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--chat-port', type=int, help='local chat completions server port')
    parser.add_argument('--model', default='fixture')
    parser.add_argument('--style', default='wire')
    parser.add_argument('--until-eof', action='store_true')
    parser.add_argument('--delay', type=int, metavar='SECONDS', default=0,
                        help='fixture only, non-negative seconds')
    args = parser.parse_args()
    if args.chat_port is not None and not 1 <= args.chat_port <= 65535:
        parser.error('invalid chat port')
    if args.delay < 0:
        parser.error("negative delay")
    with ThreadingHTTPServer(('127.0.0.1', 18748), Service) as server:
        if args.until_eof:
            def watch():
                sys.stdin.buffer.read()
                server.shutdown()
            threading.Thread(target=watch, daemon=True).start()
        server.serve_forever()
