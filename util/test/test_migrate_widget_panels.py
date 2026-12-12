import importlib.util
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "migrate-widget-panels.py"
spec = importlib.util.spec_from_file_location("migrate_widget_panels", SCRIPT)
migrate = importlib.util.module_from_spec(spec)
spec.loader.exec_module(migrate)


class MigrateWidgetPanelsTests(unittest.TestCase):
    def test_adds_units_and_converts_button_font(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<bsbPanel>\n"
            " <width>300</width>\n"
            ' <bsbObject type="BSBButton">\n'
            "  <fontsize>10</fontsize>\n"
            " </bsbObject>\n"
            "</bsbPanel>\n"
            "</CsoundSynthesizer>\n"
        )
        migrated, changes = migrate.migrate_text(text)
        self.assertIn('<bsbPanel units="pt">', migrated)
        self.assertIn("<fontsize>13.3333</fontsize>", migrated)
        self.assertIn("<width>300</width>", migrated)
        self.assertEqual(len(changes), 2)

    def test_only_button_and_dropdown_fonts_change(self):
        text = (
            "<bsbPanel>\n"
            ' <bsbObject type="BSBLabel">\n'
            "  <fontsize>10</fontsize>\n"
            " </bsbObject>\n"
            ' <bsbObject type="BSBButton">\n'
            "  <fontsize>12</fontsize>\n"
            " </bsbObject>\n"
            ' <bsbObject type="BSBDropdown">\n'
            "  <fontsize>11</fontsize>\n"
            " </bsbObject>\n"
            "</bsbPanel>\n"
        )
        migrated, changes = migrate.migrate_text(text)
        self.assertIn("<fontsize>10</fontsize>", migrated)   # label untouched
        self.assertIn("<fontsize>16</fontsize>", migrated)   # 12 * 4/3
        self.assertIn("<fontsize>14.6667</fontsize>", migrated)
        self.assertEqual(len(changes), 3)  # units + two fonts

    def test_already_migrated_panel_is_untouched(self):
        text = (
            '<bsbPanel units="pt">\n'
            ' <bsbObject type="BSBButton">\n'
            "  <fontsize>10</fontsize>\n"
            " </bsbObject>\n"
            "</bsbPanel>\n"
        )
        migrated, changes = migrate.migrate_text(text)
        self.assertEqual(migrated, text)
        self.assertEqual(changes, [])

    def test_panel_without_buttons_only_gets_the_marker(self):
        text = '<bsbPanel>\n <width>10</width>\n</bsbPanel>\n'
        migrated, changes = migrate.migrate_text(text)
        self.assertEqual(migrated,
                         '<bsbPanel units="pt">\n <width>10</width>\n'
                         "</bsbPanel>\n")
        self.assertEqual(changes, ['units="pt"'])

    def test_text_outside_the_panel_is_untouched(self):
        text = (
            'print("<bsbPanel> not a panel")\n'
            "<bsbPanel>\n</bsbPanel>\n"
            'x = 1\n'
        )
        migrated, _changes = migrate.migrate_text(text)
        self.assertTrue(migrated.startswith(
            'print("<bsbPanel> not a panel")\n'))
        self.assertIn('<bsbPanel units="pt">', migrated)
        self.assertTrue(migrated.endswith("x = 1\n"))

    def test_multiple_panels_are_migrated_independently(self):
        text = (
            '<bsbPanel units="pt">\n'
            ' <bsbObject type="BSBButton">\n'
            "  <fontsize>10</fontsize>\n"
            " </bsbObject>\n"
            "</bsbPanel>\n"
            "<bsbPanel>\n"
            ' <bsbObject type="BSBLabel">\n'
            "  <fontsize>10</fontsize>\n"
            " </bsbObject>\n"
            "</bsbPanel>\n"
        )
        migrated, changes = migrate.migrate_text(text)
        self.assertEqual(migrated.count('units="pt"'), 2)
        # The first button was already migrated and must not be scaled again.
        self.assertIn("<fontsize>10</fontsize>", migrated)
        self.assertEqual(changes, ['units="pt"'])

    def test_line_endings_are_preserved(self):
        text = (
            "<bsbPanel>\r\n"
            ' <bsbObject type="BSBButton">\r\n'
            "  <fontsize>10</fontsize>\r\n"
            " </bsbObject>\r\n"
            "</bsbPanel>\r\n"
        )
        migrated, _changes = migrate.migrate_text(text)
        self.assertNotIn("\n", migrated.replace("\r\n", ""))
        self.assertIn("<fontsize>13.3333</fontsize>", migrated)

    def test_spacing_before_the_panel_close_is_normalized(self):
        migrated, _changes = migrate.migrate_text(
            "<bsbPanel >\n</bsbPanel>\n")
        self.assertTrue(migrated.startswith('<bsbPanel units="pt">'))


if __name__ == "__main__":
    unittest.main()
