from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from Tools.strymon import catalog, parse


class TestSelection(unittest.TestCase):
    def config(self, lines):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "selection"
            path.write_text("\n".join(lines))
            return parse(path)

    def test_order_and_exclusion(self):
        names = list(catalog)
        lines = ["[ ] " + k for k in names]
        self.assertEqual(self.config(lines), [])
        lines[0] = "[x] " + names[0]
        lines[-1] = "[X] " + names[-1] + " # comment"
        self.assertEqual(self.config(reversed(lines)), [names[0], names[-1]])

    def test_reject_incomplete_duplicate_and_typo(self):
        lines = ["[x] " + k for k in catalog]
        for bad in (lines[1:], lines + lines[:1], lines + ["[x] UNKNOWN"], lines + ["oops"]):
            with self.assertRaises(SystemExit):
                self.config(bad)

    def test_unique_codes(self):
        self.assertEqual(len(catalog), len({v[1] for v in catalog.values()}))
