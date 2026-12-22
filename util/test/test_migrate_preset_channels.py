import importlib.util
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "migrate-preset-channels.py"
spec = importlib.util.spec_from_file_location("migrate_preset_channels", SCRIPT)
migrate = importlib.util.module_from_spec(spec)
spec.loader.exec_module(migrate)


class MigratePresetChannelsTests(unittest.TestCase):
    def test_replaces_all_legacy_channels(self):
        text = (
            'chnset(0, "_SetPresetIndex")\n'
            'outvalue "_GetPresetNumber", p4\n'
            'Sname = "_GetPresetName"\n'
            '<objectName>_SetPreset</objectName>\n'
            'x = "_GetPresetIndex"\n'
        )
        migrated, changes = migrate.migrate_text(text)
        self.assertIn('chnset(0, "_PresetIndex")', migrated)
        self.assertIn('outvalue "_PresetIndex", p4', migrated)
        self.assertIn('Sname = "_PresetName"', migrated)
        self.assertIn("<objectName>_PresetIndex</objectName>", migrated)
        self.assertIn('x = "_PresetIndex"', migrated)
        self.assertEqual(migrated.count("_PresetIndex"), 4)
        self.assertEqual(migrated.count("_PresetName"), 1)
        self.assertEqual(len(changes), 5)

    def test_does_not_touch_partial_identifiers(self):
        text = (
            'my_SetPresetIndex = 1\n'
            '_SetPresetIndex2 = 2\n'
            'x_SetPreset = 3\n'
            '_GetPresetName_extra = 4\n'
        )
        migrated, changes = migrate.migrate_text(text)
        self.assertEqual(migrated, text)
        self.assertEqual(changes, [])

    def test_idempotent(self):
        text = 'outvalue "_SetPresetIndex", 1\n<objectName>_GetPresetName</objectName>\n'
        once, changes = migrate.migrate_text(text)
        twice, changes_again = migrate.migrate_text(once)
        self.assertEqual(once, twice)
        self.assertNotEqual(changes, [])
        self.assertEqual(changes_again, [])

    def test_preserves_line_endings(self):
        text = 'a "_SetPresetIndex"\r\nb "_GetPresetName"\r\n'
        migrated, _changes = migrate.migrate_text(text)
        self.assertNotIn("\n", migrated.replace("\r\n", ""))
        self.assertIn('a "_PresetIndex"\r\n', migrated)
        self.assertIn('b "_PresetName"\r\n', migrated)

    def test_set_preset_does_not_match_set_preset_index_twice(self):
        text = 'outvalue "_SetPresetIndex", 1\n'
        migrated, changes = migrate.migrate_text(text)
        self.assertEqual(migrated, 'outvalue "_PresetIndex", 1\n')
        self.assertEqual(len(changes), 1)
        self.assertIn("_SetPresetIndex -> _PresetIndex (1)", changes[0])


if __name__ == "__main__":
    unittest.main()
