"""Regressões da montagem do arquivo único."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.build import assemble


class BuildTests(unittest.TestCase):
    def setUp(self):
        folder = TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.source = Path(folder.name)
        self.manifest = self.source / "manifest.txt"
        (self.source / "a.luau.inc").write_bytes(b"end\r\n")
        (self.source / "b.luau.inc").write_bytes(b"do\n")

    def test_manifest_order_and_crlf(self):
        self.manifest.write_bytes(b"b.luau.inc\na.luau.inc\n")
        self.assertEqual(assemble(self.source), b"do\r\nend\r\n")

    def test_inconsistent_manifest(self):
        for names in ("a", "aba", "abc", ""):
            with self.subTest(names=names), self.assertRaises(ValueError):
                self.manifest.write_text("".join(f"{n}.luau.inc\n" for n in names), encoding="utf-8")
                assemble(self.source)
