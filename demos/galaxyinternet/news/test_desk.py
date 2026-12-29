# SPDX-License-Identifier: MIT
from pathlib import Path
import tempfile
import threading
import unittest
from types import SimpleNamespace
from unittest.mock import MagicMock, patch
from enable import enable, decision, feed, agency, local_agency
from joint import combine
from service import render

HERE = Path(__file__).resolve().parent
SAMPLE = HERE.parent / 'base/posts.py'
ROW = b'[11:05:17][effect_impl.cpp:22746]: [2210.1.1] Log effect, file: '
POLICY = ROW + b'events/gi_news.txt line: 15. GI_NEWS cautious country=00000000\r\n'
OPEN = ROW + b'common/decisions/gi_open.txt line: 11. GI_LOCAL_OPEN country=00000000\r\n'


class TestDesk(unittest.TestCase):
    def setUp(self):
        ns = {'__name__': 'local', 'args': SimpleNamespace(country=0)}
        exec(enable(combine(SAMPLE.read_text('utf8'), HERE)), ns)
        self.ns = ns
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.box = Path(tmp.name).resolve() / 'game/mis/mailbox'
        self.desk = ns['Desk'](self.box)
        self.log = self.desk.log
        self.log.parent.mkdir(parents=True)
        self.log.write_bytes(POLICY + OPEN)

    def test_sources(self):
        self.assertIn('GI_LOCAL_OPEN', decision((HERE/'gi_open.txt').read_text('utf8')))
        facts = self.ns['facts']
        self.assertEqual([x['id'] for x in facts(self.log, 0)], [1, 2])
        self.log.write_bytes(POLICY + OPEN.replace(b'00000000', b'00000001'))
        self.assertEqual([x['id'] for x in facts(self.log, 0)], [1])
        self.assertEqual(facts(self.log, 1), [])
        self.log.write_bytes(OPEN + POLICY.replace(b'events/', b'other/') + POLICY[:-2])
        self.assertEqual(facts(self.log, 0), [])
        self.log.write_bytes(POLICY + OPEN + POLICY.replace(b'cautious', b'proactive'))
        self.assertEqual([x['value'] for x in facts(self.log, 0)], ['proactive'])

    def test_replies(self):
        checked = self.ns['checked']
        r = dict(session=self.desk.session, request='a'*32, facts=self.ns['facts'](self.log, 0))
        ok = dict(session=r['session'], request=r['request'], lines=render(r, 'fixture', 'brief'))
        self.assertEqual(checked(r, ok), ok['lines'])
        for update in [dict(session=self.ns['Desk'](self.box).session), dict(request='b'*32),
                       dict(command='anything'), *[dict(lines=['2210年1月1日首次接触协议改为谨慎', text]) for text in
                       ['积极', '§R', 'a\nb', 'x'*33, '[Scope]', '$KEY$', '', 5]]]:
            with self.assertRaises(ValueError):
                checked(r, ok | update)

    def refresh(self, mark):
        self.desk.tick()
        response = self.desk.poll(mark * 32, 'news.contact')
        self.assertEqual(response['request_id'], mark * 32)
        return response['lines']

    def test_generation_has_no_read_deadline(self):
        request = dict(session=self.desk.session, request='a' * 32, facts=self.ns['facts'](self.log, 0))
        reply = dict(session=request['session'], request=request['request'],
                     lines=render(request, 'fixture', 'brief'))
        client = MagicMock()
        response = client.getresponse.return_value.__enter__.return_value
        response.status = 200
        response.read.return_value = self.ns['encode'](reply)
        with patch('http.client.HTTPConnection', return_value=client):
            self.assertEqual(self.ns['exchange'](request), reply)
            client.sock.settimeout.assert_called_once_with(None)
            client.reset_mock()
            client.getresponse.return_value.status = 200
            client.getresponse.return_value.read.return_value = self.ns['encode'](
                dict(response=self.ns['encode'](dict(lines=[reply['lines'][0], '十年内不能再改。'])).decode()))
            self.assertEqual(render(request, 'mock', 'wire')[1], '十年内不能再改。')
            client.sock.settimeout.assert_called_once_with(None)

    def test_prompt_scope(self):
        import json
        request = dict(session=self.desk.session, request='e' * 32, facts=self.ns['facts'](self.log, 0))
        client = MagicMock()
        response = client.getresponse.return_value
        response.status = 200
        lines = ['2210年1月1日，首次接触协议改为谨慎。', '十年内不能再改。']
        with patch('http.client.HTTPConnection', return_value=client):
            for second in (lines[1], '首次接触协议改为谨慎。'):
                content = json.dumps(dict(lines=[lines[0], second]))
                response.read.return_value = self.ns['encode'](dict(choices=[dict(message=dict(content=content))]))
                if second == lines[1]:
                    self.assertEqual(render(request, 'mock', 'wire', 1234), lines)
                else:
                    with self.assertRaises(ValueError):
                        render(request, 'mock', 'wire', 1234)
                payload = json.loads(client.request.call_args.args[2])
                system, user = payload['messages']
                self.assertNotIn(request['session'], system['content'])
                self.assertEqual(json.loads(user['content']),
                                 dict(date='2210年1月1日', first_contact_protocol='谨慎'))

    def test_empty_and_runner(self):
        self.assertIn('自动', self.desk.poll('a' * 32, 'news.contact')['lines'][1])
        with self.assertRaises(ValueError):
            enable(combine(SAMPLE.read_text('utf8'), HERE).replace('run(box,stop):', 'run(box,stop,extra):'))

    def test_one_edition(self):
        started, finish = threading.Event(), threading.Event()
        calls = []

        def delayed(request):
            calls.append(request)
            started.set()
            finish.wait(3)
            return dict(session=request['session'], request=request['request'],
                        lines=render(request, 'fixture', 'brief'))

        self.ns['exchange'] = delayed
        self.log.write_bytes(POLICY)
        now = 0
        self.ns['time'] = SimpleNamespace(monotonic=lambda: now)
        flash = self.refresh('a')
        self.assertTrue(started.wait(2))
        now += 86400
        self.assertIn('谨慎', flash[1])
        self.log.write_bytes(POLICY + OPEN)
        self.assertEqual(self.refresh('b'), flash)
        self.assertEqual(self.refresh('c'), flash)
        finish.set()
        self.wait_workers()
        story = self.refresh('d')
        self.assertIn(calls[0]['request'][:6], story[1])
        self.assertEqual(self.refresh('e'), story)
        self.assertEqual(len(calls), 1)

    def wait_workers(self):
        for _ in range(2):
            self.assertTrue(self.desk.slots.acquire(timeout=3))
        self.desk.slots.release(2)

    def test_old_finishes_last(self):
        started, finish = threading.Event(), threading.Event()
        calls = []

        def out_of_order(request):
            calls.append(request['request'])
            if len(calls) == 1:
                started.set()
                finish.wait(4)
            return dict(session=request['session'], request=request['request'],
                        lines=render(request, 'fixture', 'brief'))

        self.ns['exchange'] = out_of_order
        self.assertIn('谨慎', self.refresh('a')[1])
        self.assertTrue(started.wait(2))
        self.log.write_bytes(POLICY + OPEN + POLICY.replace(b'cautious', b'proactive'))
        self.assertIn('积极', self.refresh('b')[1])
        self.assertTrue(self.desk.slots.acquire(timeout=2))
        self.desk.slots.release()
        current = self.refresh('c')
        self.assertIn('积极', current[0])
        self.assertIn(calls[1][:6], current[1])
        finish.set()
        self.wait_workers()
        self.assertEqual(self.refresh('d'), current)
        self.assertEqual(len(set(calls)), 2)
        self.log.write_bytes(POLICY + OPEN + POLICY.replace(b'cautious', b'proactive') + POLICY)
        self.assertIn('谨慎', self.refresh('e')[1])
        self.wait_workers()
        self.assertIn(calls[2][:6], self.refresh('f')[1])

    def test_unopened(self):
        calls = []

        def write(request):
            calls.append(request)
            return dict(session=request['session'], request=request['request'],
                        lines=render(request, 'fixture', 'brief'))

        self.ns['exchange'] = write
        flash = self.desk.tick()
        self.assertEqual(flash['stage'], 'flash')
        self.wait_workers()
        story = self.desk.tick()
        self.assertEqual(story['stage'], 'story')
        self.assertEqual(story['fact'], flash['fact'])
        self.assertIsNone(self.desk.tick())
        self.assertEqual(self.desk.poll('f'*32, 'news.contact')['lines'], story['lines'])
        self.assertEqual(len(calls), 1)
        self.assertEqual(calls[0]['facts'], [flash['fact']])
        self.assertFalse(self.box.exists())

    def test_bindings(self):
        controls = feed('gir4_newstext=news.contact\n')
        self.assertEqual(controls.count('=news.contact'), 3)
        self.assertEqual(feed(controls), controls)
        with self.assertRaises(ValueError):
            feed(controls.replace('gir4_r4post=news.contact', 'gir4_r4post=other'))
        self.assertIn('本局报道', agency(' gir4_p4by:0 "old"'))
        self.assertIn('gir4_p4body', local_agency('name = "gir4_p8body"'))

    def test_failure_does_not_resubmit(self):
        calls = []

        def failed(request):
            calls.append(request)
            raise TimeoutError()

        self.ns['exchange'] = failed
        flash = self.refresh('a')
        self.wait_workers()
        self.assertIn('谨慎', flash[1])
        self.assertEqual(self.refresh('b'), flash)
        self.assertEqual(len(calls), 1)


if __name__ == '__main__':
    unittest.main()
