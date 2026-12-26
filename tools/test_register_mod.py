# SPDX-License-Identifier: MPL-2.0
import json
from pathlib import Path
import tempfile
import unittest

from register_mod import inventory, register


class Registration(unittest.TestCase):
    def test_refresh(self):
        with tempfile.TemporaryDirectory(dir='.') as temp:
            d = Path(temp)
            p = d / 'profile.json'
            base = dict(format=1, sha256='a' * 64, entries={}, other=['unchanged'])
            p.write_text(json.dumps(base))
            root = d / 'sample'
            root.mkdir()
            (root / 'descriptor.mod').write_bytes(b'name="Demo"')
            source = root / 'mis' / 'data.txt'
            source.parent.mkdir()
            source.write_bytes(b'one')
            first = register(p, root, p)
            source.write_bytes(b'two')
            self.assertNotEqual(first, inventory(root))
            second = register(p, root, p)
            doc = json.loads(p.read_bytes())
            self.assertEqual(doc.pop('mod_resources'), second)
            self.assertEqual(doc, base)
            before = p.read_bytes()
            with self.assertRaises(ValueError):
                register(p, root, root / 'profile.json')
            source.write_bytes(b'')
            with self.assertRaises(ValueError):
                register(p, root, p)
            self.assertEqual(p.read_bytes(), before)


if __name__ == '__main__':
    unittest.main()
