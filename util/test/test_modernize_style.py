import importlib.util
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "modernize-style.py"
spec = importlib.util.spec_from_file_location("modernize_style", SCRIPT)
style = importlib.util.module_from_spec(spec)
spec.loader.exec_module(style)


LEGACY_PANEL = """<bsbPanel>
 <bgcolor mode="background">
   <r>0</r>
   <g>0</g>
   <b>0</b>
 </bgcolor>
 <bsbObject type="BSBLabel" version="2">
  <label>Test</label>
  <color>
   <r>255</r>
   <g>255</g>
   <b>255</b>
  </color>
 </bsbObject>
</bsbPanel>
"""


class ModernizeStyleTests(unittest.TestCase):
    def test_panel_with_units_attribute_is_matched(self):
        text = '<bsbPanel units="pt">\n</bsbPanel>'
        match = style.PANEL_RE.search(text)
        self.assertIsNotNone(match)
        self.assertEqual(match.group(0), text)

    def test_panel_without_attributes_is_matched(self):
        match = style.PANEL_RE.search(LEGACY_PANEL)
        self.assertIsNotNone(match)
        self.assertEqual(match.group(0), LEGACY_PANEL.rstrip("\n"))

    def test_process_file_does_not_skip_point_panels(self):
        panel = LEGACY_PANEL.replace("<bsbPanel>", '<bsbPanel units="pt">')
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.csd"
            path.write_text("<CsoundSynthesizer>\n</CsoundSynthesizer>\n"
                            + panel, encoding="utf-8")
            _stats, notes, changed = style.process_file(path, dry_run=True)
        self.assertTrue(changed)
        self.assertFalse(any("no <bsbPanel>" in note for note in notes))


if __name__ == "__main__":
    unittest.main()
