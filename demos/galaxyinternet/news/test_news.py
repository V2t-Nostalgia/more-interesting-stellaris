# SPDX-License-Identifier: MIT
import io
import unittest
from source import first
from responder import report

ROW = (b"[03:21:09][effect_impl.cpp:22746]: [2242.2.30] Log effect, file: "
       b"events/gi_news.txt line: 14. GI_NEWS cautious country=00000000\r\n")

class News(unittest.TestCase):
    def test_source(self):
        for bad in (ROW[:-2], ROW.replace(b"gi_news", b"other"),
                    ROW.replace(b"cautious", b"unknown"), b"extra " + ROW):
            self.assertIsNone(first(io.BytesIO(bad), 0))
        self.assertIsNone(first(io.BytesIO(ROW), None))
        self.assertIsNone(first(io.BytesIO(ROW), 1))
        second = ROW.replace(b"cautious", b"proactive")
        self.assertEqual(first(io.BytesIO(ROW + second), 0), b"cautious 2242.2.30\n")
        self.assertEqual(first(io.BytesIO(second), 0), b"proactive 2242.2.30\n")

    def test_copy(self):
        self.assertIn("尚未", report(None)[0])
        a = report(b"cautious 2242.2.30\n")
        self.assertIn("2242年2月30日", a[0])
        self.assertIn("谨慎", a[1])
        self.assertIn("10%", report(b"proactive 2210.01.01\n")[1])
        for fact in (b"", b"cautious 2200.2.31\n", b"proactive 2210.13.1\n",
                     b"unknown 2200.1.1\n", b"cautious 2210.1.1\nextra"):
            with self.assertRaises(ValueError):
                report(fact)

if __name__ == "__main__":
    unittest.main()
