import importlib.util
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "migrate-graph-widgets.py"
spec = importlib.util.spec_from_file_location("migrate_graph_widgets", SCRIPT)
migrate = importlib.util.module_from_spec(spec)
spec.loader.exec_module(migrate)


def graph_xml(object_name="", object_name2="", extra=""):
    return f''' <bsbObject type="BSBGraph" version="2">
  <objectName>{object_name}</objectName>
  <x>10</x>
  <y>20</y>
  <width>300</width>
  <height>150</height>
  <uuid>{{11111111-2222-3333-4444-555555555555}}</uuid>
  <widgetName/>
  <visible>true</visible>
  <enabled>true</enabled>
  <midichan>0</midichan>
  <midicc>-3</midicc>
  <description/>
  <value>0</value>
  <objectName2>{object_name2}</objectName2>
  <zoomx>1.00000000</zoomx>
  <zoomy>1.00000000</zoomy>
  <dispx>1.00000000</dispx>
  <dispy>1.00000000</dispy>
  <modex>lin</modex>
  <modey>lin</modey>
  {extra}
  <all>true</all>
  <bgcolor>#000000</bgcolor>
 </bsbObject>
'''


def csd(code, panel_objects):
    return (
        "<CsoundSynthesizer>\n<CsInstruments>\n" + code
        + "</CsInstruments>\n<CsScore>\n</CsScore>\n"
        "<bsbPanel units=\"pt\">\n" + panel_objects
        + "</bsbPanel>\n</CsoundSynthesizer>\n"
    )


class MigrateGraphWidgetsTests(unittest.TestCase):
    def test_table_graph_becomes_table_plot(self):
        text = csd(
            'instr 1\n'
            '  outvalue "graph1/findtable", ktab\n'
            'endin\n',
            graph_xml("graph1"))
        migrated, changes = migrate.migrate_text(text)
        self.assertIn('type="BSBTableDisplay"', migrated)
        self.assertNotIn('type="BSBGraph"', migrated)
        self.assertIn('chnset ktab, "graph1"', migrated)
        self.assertNotIn("findtable", migrated)
        self.assertIn("<background>#000000</background>", migrated)
        self.assertIn("<plottype>line</plottype>", migrated)
        self.assertTrue(changes)

    def test_dispfft_graph_becomes_spectrograph(self):
        text = csd(
            'instr 1\n'
            '  dispfft asig, 0.05, 4096\n'
            '  outvalue "graph2/findfft", "asig"\n'
            'endin\n',
            graph_xml("graph2"))
        migrated, changes = migrate.migrate_text(text)
        self.assertIn('type="BSBSpectrograph"', migrated)
        self.assertIn('<objectName>graph2</objectName>', migrated)
        self.assertIn('chnset asig, "graph2"', migrated)
        self.assertNotIn("dispfft", migrated)
        self.assertNotIn("findfft", migrated)
        self.assertIn("<fftsize>4096</fftsize>", migrated)
        self.assertIn("<updatefreq>20</updatefreq>", migrated)
        self.assertTrue(changes)

    def test_display_graph_becomes_named_scope(self):
        text = csd(
            'instr 1\n'
            '  display adisp, 0.01\n'
            '  outvalue "graph3/findaudio", "adisp"\n'
            'endin\n',
            graph_xml("graph3"))
        migrated, changes = migrate.migrate_text(text)
        self.assertIn('type="BSBScope"', migrated)
        self.assertIn("<objectName/>", migrated)
        self.assertIn("<objectName2>graph3</objectName2>", migrated)
        self.assertIn("<source>named</source>", migrated)
        self.assertIn('chnset adisp, "graph3"', migrated)
        self.assertNotIn("display adisp", migrated)
        self.assertNotIn("findaudio", migrated)

    def test_graph_without_channel_falls_back_to_signal_name(self):
        text = csd(
            'instr 1\n'
            '  dispfft(carrier, 0.1, 2048)\n'
            'endin\n',
            graph_xml())
        migrated, _changes = migrate.migrate_text(text)
        self.assertIn('type="BSBSpectrograph"', migrated)
        self.assertIn("<objectName>carrier</objectName>", migrated)
        self.assertIn('chnset(carrier, "carrier")', migrated)

    def test_table_channel_negative_value_becomes_positive(self):
        text = csd(
            'instr 1\n'
            '  chnset -(kwinshape+1), "ftab"\n'
            'endin\n',
            graph_xml("ftab"))
        migrated, _changes = migrate.migrate_text(text)
        self.assertIn('type="BSBTableDisplay"', migrated)
        self.assertIn('chnset (kwinshape+1), "ftab"', migrated)

    def test_object_name2_table_channel_is_preserved(self):
        text = csd(
            'instr 1\n'
            '  outvalue "dispSHAPE", 501+kselect\n'
            'endin\n',
            graph_xml("", "dispSHAPE"))
        migrated, _changes = migrate.migrate_text(text)
        self.assertIn('type="BSBTableDisplay"', migrated)
        self.assertIn("<objectName>dispSHAPE</objectName>", migrated)
        self.assertNotIn("objectName2", migrated)

    def test_migrated_panel_is_valid_xml_and_idempotent(self):
        text = csd(
            'instr 1\n'
            '  dispfft asig, 0.1, 1024\n'
            '  display adisp, 0.01\n'
            '  outvalue "g1/findtable", ktab\n'
            '  outvalue "g2/findfft", "asig"\n'
            '  outvalue "g3/findaudio", "adisp"\n'
            'endin\n',
            graph_xml("g1") + graph_xml("g2") + graph_xml("g3"))
        migrated, changes = migrate.migrate_text(text)
        self.assertTrue(changes)
        panel = migrated[migrated.index("<bsbPanel"):migrated.index("</bsbPanel>") + 11]
        ET.fromstring(panel)
        again, second_changes = migrate.migrate_text(migrated)
        self.assertEqual(again, migrated)
        self.assertEqual(second_changes, [])

    def test_unquoted_paths_with_spaces_are_resolved(self):
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory) / "Live Collection"
            folder.mkdir()
            path = folder / "Live_Granular.csd"
            path.write_text("", encoding="utf-8")
            resolved = migrate.resolve_cli_paths(
                [str(Path(directory) / "Live"), "Collection/Live_Granular.csd"])
            self.assertEqual(resolved, [str(path)])

    def test_line_endings_are_preserved(self):
        text = csd(
            'instr 1\r\n'
            '  dispfft asig, 0.1, 1024\r\n'
            'endin\r\n',
            graph_xml("g1")).replace("\n", "\r\n")
        migrated, _changes = migrate.migrate_text(text)
        self.assertNotIn("\n", migrated.replace("\r\n", ""))
        self.assertIn('chnset asig, "g1"', migrated)


if __name__ == "__main__":
    unittest.main()
