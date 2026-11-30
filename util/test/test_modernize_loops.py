#!/usr/bin/env python3
"""Tests for the loop modernizer (util/dev/modernize-loops.py).

Run with:
    python3 -m unittest discover -s util/test -p 'test_*.py'
"""

import importlib.util
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "modernize-loops.py"
spec = importlib.util.spec_from_file_location("modernize_loops", SCRIPT)
modernize_loops = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = modernize_loops
spec.loader.exec_module(modernize_loops)


def convert(source, **kwargs):
    return modernize_loops.transform(
        source, modernize_loops.Options(**kwargs))


class SimpleLoopTests(unittest.TestCase):
    def test_loop_lt_becomes_for_and_drops_the_counter_init(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  i = 0\n"
            "loop:\n"
            "  print i\n"
            "  loop_lt i, 1, 5, loop\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        text, report = convert(source)
        self.assertIn("  for i in [0 ... 4] do\n", text)
        self.assertIn("    print i\n", text)
        self.assertIn("  od\n", text)
        self.assertNotIn("  i = 0\n", text)
        self.assertNotIn("loop_lt", text)
        self.assertEqual(report.removed_initializations, 1)
        self.assertEqual(len(report.converted), 1)
        self.assertFalse(report.errors)

    def test_non_unit_step_becomes_while(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  i = 0\n"
            "loop:\n"
            "  print i\n"
            "  loop_lt i, 2, 6, loop\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        text, report = convert(source)
        self.assertIn("  i = 0\n", text)  # needed by the while
        self.assertIn("  while i < 6 do\n", text)
        self.assertIn("    i += 2\n", text)
        self.assertIn("  od\n", text)
        self.assertFalse(report.errors)

    def test_nested_loops_are_indented(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  j = 0\n"
            "outer:\n"
            "  k = 0\n"
            "inner:\n"
            "  print j, k\n"
            "  loop_lt k, 1, 2, inner\n"
            "  loop_lt j, 1, 3, outer\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        text, report = convert(source)
        self.assertIn("  for j in [0 ... 2] do\n", text)
        self.assertIn("    for k in [0 ... 1] do\n", text)
        self.assertIn("      print j, k\n", text)
        self.assertIn("    od\n", text)
        self.assertIn("  od\n", text)
        self.assertFalse(report.errors)

    def test_label_and_loop_comments_are_preserved(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  i = 0\n"
            "seq:  ; the outer loop\n"
            "  print i\n"
            "  loop_lt i, 1, 5, loop  ; five times\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        # The label does not match the loop target; use the right name.
        source = source.replace("seq:", "loop:")
        text, report = convert(source)
        self.assertIn("for i in [0 ... 4] do  ; the outer loop", text)
        self.assertIn("od  ; five times", text)
        self.assertFalse(report.errors)


class IgotoTests(unittest.TestCase):
    SOURCE = (
        "<CsInstruments>\n"
        "instr 1\n"
        "  n = 0\n"
        "loop:\n"
        "  n += 1\n"
        "  if n < 3 igoto loop\n"
        "endin\n"
        "</CsInstruments>\n"
    )

    def test_default_is_an_exact_do_while(self):
        text, report = convert(self.SOURCE)
        self.assertIn("  i_modernize_first = 1\n", text)
        self.assertIn("  while i_modernize_first == 1 do\n", text)
        self.assertIn("    i_modernize_first = (n < 3) ? 1 : 0\n", text)
        self.assertNotIn("igoto", text)
        self.assertFalse(report.errors)

    def test_pretest_mode_emits_a_warning(self):
        text, report = convert(self.SOURCE, igoto="pretest")
        self.assertIn("  while n < 3 do\n", text)
        self.assertNotIn("i_modernize_first", text)
        self.assertTrue(any("pre-test" in warning
                            for warning in report.warnings))
        self.assertFalse(report.errors)


class SafetyTests(unittest.TestCase):
    def test_arbitrary_goto_is_refused(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  goto somewhere\n"
            "somewhere:\n"
            "  print 1\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        text, report = convert(source)
        self.assertEqual(text, source)
        self.assertTrue(report.errors)
        self.assertIn("not a simple loop", report.errors[0])

    def test_two_igotos_to_one_label_are_refused(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "loop:\n"
            "  if n < 3 igoto loop\n"
            "  if n < 2 igoto loop\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        text, report = convert(source)
        self.assertEqual(text, source)
        self.assertTrue(report.errors)

    def test_block_comment_is_ignored(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  /*\n"
            "  loop:\n"
            "    loop_lt i, 1, 5, loop\n"
            "  */\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        text, report = convert(source)
        self.assertEqual(text, source)
        self.assertFalse(report.errors)

    def test_widget_panel_is_not_touched(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  i = 0\n"
            "loop:\n"
            "  print i\n"
            "  loop_lt i, 1, 2, loop\n"
            "endin\n"
            "</CsInstruments>\n"
            "<bsbPanel>\n"
            " <label>loop:</label>\n"
            "</bsbPanel>\n"
        )
        text, report = convert(source)
        self.assertIn("<label>loop:</label>\n", text)
        self.assertIn("for i in [0 ... 1] do\n", text)
        self.assertFalse(report.errors)


class CommandLineTests(unittest.TestCase):
    def test_check_and_write(self):
        source = (
            "<CsInstruments>\n"
            "instr 1\n"
            "  i = 0\n"
            "loop:\n"
            "  print i\n"
            "  loop_lt i, 1, 2, loop\n"
            "endin\n"
            "</CsInstruments>\n"
        )
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "test.csd")
            with open(path, "w", encoding="utf-8") as file:
                file.write(source)
            check = subprocess.run(
                [sys.executable, str(SCRIPT), "--check", path],
                capture_output=True, text=True, check=False)
            self.assertEqual(check.returncode, 1)
            write = subprocess.run(
                [sys.executable, str(SCRIPT), "--write", path],
                capture_output=True, text=True, check=False)
            self.assertEqual(write.returncode, 0)
            with open(path, encoding="utf-8") as file:
                converted = file.read()
            self.assertIn("for i in [0 ... 1] do", converted)
            check_again = subprocess.run(
                [sys.executable, str(SCRIPT), "--check", path],
                capture_output=True, text=True, check=False)
            self.assertEqual(check_again.returncode, 0)


if __name__ == "__main__":
    unittest.main()
