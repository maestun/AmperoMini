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

    def test_sky_profiles_preserve_ids(self):
        lines = ["[x] " + k for k in catalog]
        with TemporaryDirectory() as folder:
            path = Path(folder) / "selection"
            path.write_text("\n".join(lines).replace("SKY_BLOOM", "SKY_BLOOM = Eco")
                            .replace("SKY_CHORALE", "SKY_CHORALE = High"))
            profiles = {}
            self.assertEqual(parse(path, profiles), list(catalog))
            self.assertEqual(profiles, {"SKY_BLOOM": "Eco", "SKY_CHORALE": "High",
                                        "SKY_SHIMMER": "Reference", "SKY_MAGNETO": "Reference"})
        for key, mode in (("SKY_ROOM", "High"), ("SKY_BLOOM", "Low"), ("SKY_MAGNETO", "Live")):
            with self.assertRaises(SystemExit):
                self.config([line + " = " + mode if line.endswith(key) else line for line in lines])

    def test_live_profiles(self):
        names = list(catalog)
        lines = ["[x] " + k + (" = Live" if k in ("SKY_BLOOM", "SKY_CHORALE", "SKY_SHIMMER")
                               else "") for k in names]
        self.assertEqual(self.config(lines), names)

    def test_short_filters(self):
        from Tools.strymon import adapter_tables
        for taps in (16, 24):
            rows = [line for line in adapter_tables(taps) if line.startswith("    {")]
            self.assertEqual(len(rows), 307)
            for row in rows:
                coeff = [float(x[:-1]) for x in row.strip()[1:-2].split(", ")]
                self.assertEqual(len(coeff), taps)
                self.assertAlmostEqual(sum(coeff), 1.0, places=7)
