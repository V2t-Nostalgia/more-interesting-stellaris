# SPDX-License-Identifier: MIT
from pathlib import Path as P
import tempfile,unittest
from edition import edition
class Site(unittest.TestCase):
    def test_reopen(self):
        with tempfile.TemporaryDirectory() as tmp:
            site=P(tmp)/'site'
            for folder in ['events','common/on_actions','common/scripted_effects','mis','localisation/simp_chinese']:
                (site/folder).mkdir(parents=True)
            loc=site/'localisation/simp_chinese/gir4_l_simp_chinese.yml'
            keys='sample p0name p0by p0time p0body p0like p0reply p0share p0read'
            loc.write_text(''.join(f' gir4_{k}:0 "demo"\n' for k in keys.split()),encoding='utf8')
            script=site/'events/gir4.txt'
            script.write_text('option = { name = gir4_p0read custom_gui = "gir4_text_713_393_13" hidden_effect = { country_event = { id = gir4.9 } } }\n',encoding='utf8')
            out=P(tmp)/'news'
            edition(site,out)
            self.assertFalse((site/'common/decisions').exists())
            decision=(out/'common/decisions/gi_open.txt').read_text(encoding='utf8')
            self.assertIn('owner = { country_event = { id = gir4.1 } }',decision)
            self.assertIn('is_multiplayer = no',decision)
            self.assertIn('is_ai = no',decision)
            loc=(out/'localisation/simp_chinese/gi_open_l_simp_chinese.yml').read_bytes()
            self.assertTrue(loc.startswith(b'\xef\xbb\xbf'))
            self.assertIn('gi_open_network:0 "打开银河网"',loc.decode('utf-8-sig'))
            for f in out.rglob('*.txt'):
                self.assertNotIn('set_policy',f.read_text(encoding='utf8'))
if __name__=='__main__':
    unittest.main()
