# SPDX-License-Identifier: MIT
import tempfile
import unittest
from pathlib import Path
from responder import generate


class News(unittest.TestCase):
    def test_source(self):
        with tempfile.TemporaryDirectory() as d:
            box = Path(d)
            (box/'gi-0-1-cautious.fact').touch()
            (box/'gi-7-2-proactive.fact').touch()
            for country, label in [(None,'尚未'), (7,'积极'), (0,'谨慎'), (0,'谨慎')]:
                self.assertIn(label, generate('a'*32,'news.contact',box,country)['lines'][0])


if __name__ == '__main__':
    unittest.main()
