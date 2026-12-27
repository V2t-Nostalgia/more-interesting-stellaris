# SPDX-License-Identifier: MIT
from pathlib import Path
import tempfile
import time
import unittest
from enable import enable, decision
from joint import combine
from service import render

HERE = Path(__file__).resolve().parent
SAMPLE = HERE.parent / 'base/posts.py'
ROW = b'[11:05:17][effect_impl.cpp:22746]: [2210.1.1] Log effect, file: '
POLICY = ROW + b'events/gi_news.txt line: 15. GI_NEWS cautious\r\n'
OPEN = ROW + b'common/decisions/gi_open.txt line: 11. GI_LOCAL_OPEN\r\n'


class TestDesk(unittest.TestCase):
    def setUp(self):
        ns = {'__name__': 'local'}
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
        self.assertEqual([x['id'] for x in facts(self.log)], [1, 2])
        self.log.write_bytes(OPEN + POLICY.replace(b'events/', b'other/') + POLICY[:-2])
        self.assertEqual(facts(self.log), [])
        self.log.write_bytes(POLICY + OPEN + POLICY.replace(b'cautious', b'proactive'))
        self.assertEqual([x['value'] for x in facts(self.log)], ['proactive'])

    def test_replies(self):
        checked = self.ns['checked']
        r = dict(session=self.desk.session, request='a'*32, facts=self.ns['facts'](self.log))
        ok = dict(session=r['session'], request=r['request'], lines=render(r, 'fixture', 'brief'))
        self.assertEqual(checked(r, ok), ok['lines'])
        for update in [dict(session=self.ns['Desk'](self.box).session), dict(request='b'*32),
                       dict(command='anything'), *[dict(lines=['2210年1月1日首次接触协议改为谨慎', text]) for text in
                       ['积极', '§R', 'a\nb', 'x'*33, '[Scope]', '$KEY$', '', 5]]]:
            with self.assertRaises(ValueError):
                checked(r, ok | update)

    def test_late(self):
        gate = self.ns['threading'].Event()
        def slow(r):
            gate.wait(1)
            return dict(session=r['session'], request=r['request'], lines=['2210年1月1日首次接触协议改为谨慎', '迟稿'])
        self.ns['exchange'] = slow
        poll = self.desk.poll
        self.assertIsNone(poll('a', 'news.contact'))
        self.desk.jobs['a'] = (0, self.desk.jobs['a'][1])
        self.assertNotIn('迟稿', poll('a', 'news.contact')['lines'])
        gate.set()
        self.assertTrue(self.desk.slot.acquire(timeout=2))
        self.desk.slot.release()
        self.assertFalse(self.desk.jobs)

    def test_new_fact_during_write(self):
        def change(r):
            self.log.write_bytes(POLICY.replace(b'cautious', b'proactive'))
            return dict(session=r['session'], request=r['request'], lines=['2210年1月1日首次接触协议改为谨慎', '旧稿'])
        self.ns['exchange'] = change
        for _ in range(100):
            msg = self.desk.poll('a', 'news.contact')
            if msg:
                self.assertNotIn('旧稿', msg['lines'])
                return
            time.sleep(.01)
        self.fail('no reply')


if __name__ == '__main__':
    unittest.main()
