"""Check fixed-offset comparisons using tiny synthetic PS-X EXE files."""

from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest


class PayloadTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.exe = Path(directory.name) / "original.exe"
        self.raw = Path(directory.name) / "rebuilt.bin"
        header = bytearray(2048)
        header[:8] = b"PS-X EXE"
        struct.pack_into("<II", header, 0x18, 0x80010000, 8)
        self.exe.write_bytes(header + b"abcdefgh")

    def run_check(self, data, code, address="0x80010000"):
        self.raw.write_bytes(data)
        result = subprocess.run(
            [sys.executable, Path(__file__).with_name("compare_payload.py"),
             self.exe, self.raw, "--load-address", address],
            capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, code, result.stderr)
        return result.stdout

    def test_equal_payload(self):
        output = self.run_check(b"abcdefgh", 0)
        self.assertIn("8/8 bytes", output)
        self.assertIn("2/2 words", output)

    def test_no_realignment(self):
        output = self.run_check(b"efghabcd", 1)
        self.assertIn("0/8 bytes", output)
        self.assertIn("0/2 words", output)

    def test_first_change(self):
        output = self.run_check(b"abcdef_h", 1)
        self.assertIn("7/8 bytes", output)
        self.assertIn("1/2 words", output)
        self.assertIn("0x80010006", output)

    def test_partial_words(self):
        short = self.run_check(b"abcdefg", 1)
        self.assertIn("7/8 bytes", short)
        self.assertIn("1/2 words", short)
        long = self.run_check(b"abcdefghi", 1)
        self.assertIn("8/9 bytes", long)
        self.assertIn("2/3 words", long)

    def test_invalid_inputs(self):
        self.run_check(b"abcdefgh", 2, "0x80010004")
        self.run_check(b"", 2)
        self.run_check(self.exe.read_bytes(), 2)
        self.exe.write_bytes(self.exe.read_bytes()[:-1])
        self.run_check(b"abcdefg", 2)


if __name__ == "__main__":
    unittest.main()
