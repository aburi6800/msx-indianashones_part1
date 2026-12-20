import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import mml2psgdrv as conv


def convert_one(mml):
    warnings = []
    tracks = conv.convert([[mml]], warnings)
    return tracks[0], warnings


class TestMml2Psgdrv(unittest.TestCase):
    def test_octave_mapping_a440(self):
        # MSX BASIC O4A = 440Hz = driver note 45 (its o4 A).
        track, _ = convert_one("T120L4O4A")
        self.assertEqual(track.data, [217, 2, 208, 45, 30])

    def test_rest_and_volume_reemit(self):
        track, _ = convert_one("T120L4O4V12CR C")
        # C, rest (volume 0), C again with volume re-emitted.
        self.assertEqual(
            track.data,
            [217, 2, 212, 36, 30, 200, 0, 30, 212, 36, 30],
        )

    def test_dotted_length(self):
        track, _ = convert_one("T120L8O4C.")
        self.assertEqual(track.total_frames, 23)  # 15 * 1.5 = 22.5 -> 23

    def test_sharp_and_octave_shift(self):
        track, _ = convert_one("T120L4O4F#>C")
        self.assertEqual(track.data[3], 42)   # F#4 -> (4-1)*12+6
        self.assertEqual(track.data[5], 48)   # C5  -> (5-1)*12+0

    def test_envelope_decay_approximation(self):
        # S0M1000: volume decays 15 -> 0 over ~8.6 frames, emitted as
        # one-frame steps.  T255 L16 = 4 frames after rounding.
        track, warnings = convert_one("T255L16S0M1000O4F#")
        self.assertEqual(warnings, [])
        self.assertEqual(
            track.data,
            [217, 2, 215, 42, 1, 213, 42, 1, 212, 42, 1, 210, 42, 1],
        )

    def test_volume_cancels_envelope(self):
        track, _ = convert_one("T120L4S0M1000O4V12C")
        self.assertEqual(track.data, [217, 2, 212, 36, 30])

    def test_string_variables_and_concatenation(self):
        bas = '10 A$="CDEFG"\n20 PLAY "O4L8"+A$+A$,"O3L8"+A$+A$\n'
        statements = conv.extract_play_statements(bas, 10, 20)
        self.assertEqual(statements,
                         [["O4L8CDEFG" * 1 + "CDEFG", "O3L8CDEFG" + "CDEFG"]])
        tracks = conv.convert(statements, [])
        self.assertEqual([t.notes for t in tracks], [10, 10])

    def test_main_theme_tracks_in_sync(self):
        bas = Path(__file__).resolve().parent.parent.parent / "msx/shones/src/shones1.bas"
        if not bas.exists():
            self.skipTest("shones1.bas not present")
        statements = conv.extract_play_statements(
            bas.read_text(encoding="utf-8", errors="replace"), 8510, 8540)
        self.assertEqual(len(statements), 4)
        tracks = conv.convert(statements, [])
        frames = [t.total_frames for t in tracks]
        self.assertEqual(len(set(frames)), 1, f"track lengths differ: {frames}")


if __name__ == "__main__":
    unittest.main()
