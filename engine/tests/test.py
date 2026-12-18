import json
from pathlib import Path
import subprocess
import sys
import unittest

binary = sys.argv.pop(1) if len(sys.argv) > 1 else "./bca"
sample = Path(__file__).with_name("sample.txt").read_text()


def parse(text):
    return subprocess.run([binary, "2018"], input=text, text=True, capture_output=True)


class TestStatement(unittest.TestCase):
    def test_statement(self):
        result = parse(sample)
        self.assertEqual(result.returncode, 0, result.stderr)
        data = json.loads(result.stdout)
        self.assertEqual(data["count"], 3)
        self.assertEqual(data["closing"], "138950")
        self.assertEqual(data["debits"], "11050")
        self.assertEqual(data["transactions"][0]["balance"], "89950")
        self.assertEqual(data["transactions"][1], {
            "date": "2018-04-03", "type": "credit", "amount": "50000",
            "balance": "139950", "description": 'SETORAN 0123 REFERENCE "A"'
        })

    def test_header(self):
        header = """REKENING TAHAPAN X
KCP CONTOH
NAMA   "UJI"        NO.   REKENING   :  0012345678
ALAMAT CONTOH       HALAMAN : 1/2
KOTA                PERIODE : APRIL  2018
INDONESIA           MATA UANG : IDR
"""
        data = json.loads(parse(header + sample.replace("REKENING\n",header)).stdout)
        self.assertEqual(data["account"], {"number":"0012345678", "holder":'NAMA "UJI"',
                                           "type":"TAHAPAN X", "branch":"KCP CONTOH"})
        self.assertEqual(data["period"], "APRIL 2018")
        self.assertFalse(data["currency_assumed"])
        self.assertNotIn("ALAMAT", str(data))

    def test_optional_header(self):
        data = json.loads(parse("NO REKENING: 0012345678\n" + sample).stdout)
        self.assertIsNone(data["account"]["holder"])
        self.assertIsNone(data["period"])
        self.assertTrue(data["currency_assumed"])

    def test_bad_header(self):
        for header in ("MATA UANG : USD", "NO. REKENING : 1X", "NO. REKENING : "+ "1"*33,
                       "NO. REKENING : 222"):
            text = "NO. REKENING : 111\n" + sample.replace("REKENING\n",header+"\n")
            with self.subTest(header=header):
                result = parse(text)
                self.assertEqual(result.returncode, 1)
                self.assertFalse(result.stdout)

    def test_localized(self):
        text = sample.translate(str.maketrans(".,", ",.")).replace("\n", "\r\n")
        self.assertEqual(parse(text).stdout, parse(sample).stdout)

    def test_rejections(self):
        for original, replacement in [
            ("02/04", "31/04"), ("100.50", "10,0.50"), ("100.50", "9"*30+".00"),
            ("1,399.50", "1,399.51"), ("110.50 2", "110.50 1"),
            ("500.00 1\n", "501.00 1\n"), ("SALDO AKHIR : 1,389.50", ""),
            ("REFERENCE", "R"*1024), ("REFERENCE", "05/04 BAD ROW"),
        ]:
            with self.subTest(original=original):
                result = parse(sample.replace(original, replacement, 1))
                self.assertEqual(result.returncode, 1)
                self.assertEqual(result.stdout, "")
                self.assertIn("Line ", result.stderr)


if __name__ == "__main__":
    unittest.main()
