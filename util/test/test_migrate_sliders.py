import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "migrate-sliders.py"

CSD = """<CsoundSynthesizer>
<CsInstruments>
instr 1
endin
</CsInstruments>
<CsScore>
</CsScore>
</CsoundSynthesizer>
<bsbPanel units="pt">
 <bgcolor mode="background">#f0f0f0</bgcolor>
 <bsbObject type="BSBVSlider" version="2">
  <objectName>s1</objectName>
  <x>10</x>
  <y>10</y>
  <width>20</width>
  <height>100</height>
  <minimum>0</minimum>
  <maximum>1</maximum>
 </bsbObject>
</bsbPanel>
"""


class MigrateSlidersCliTests(unittest.TestCase):
    def run_script(self, *args):
        return subprocess.run([sys.executable, str(SCRIPT), *map(str, args)],
                              capture_output=True, text=True)

    def test_multiple_files_are_migrated(self):
        with tempfile.TemporaryDirectory() as directory:
            first = Path(directory) / "first.csd"
            second = Path(directory) / "second.csd"
            first.write_text(CSD, encoding="utf-8")
            second.write_text(CSD, encoding="utf-8")

            result = self.run_script(first, second)

            self.assertEqual(result.returncode, 0, result.stderr)
            for path in (first, second):
                self.assertIn("<flatStyle>true</flatStyle>",
                              path.read_text(encoding="utf-8"))

    def test_directory_is_scanned_recursively(self):
        with tempfile.TemporaryDirectory() as directory:
            nested = Path(directory) / "nested"
            nested.mkdir()
            path = nested / "slider.csd"
            path.write_text(CSD, encoding="utf-8")

            result = self.run_script(directory)

            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("<flatStyle>true</flatStyle>",
                          path.read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
