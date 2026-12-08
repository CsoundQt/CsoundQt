import importlib.util
import unittest
from pathlib import Path

SCRIPT = Path(__file__).parent.parent / "dev" / "modernize-syntax.py"
spec = importlib.util.spec_from_file_location("modernize_csd_code", SCRIPT)
modernize = importlib.util.module_from_spec(spec)
spec.loader.exec_module(modernize)


class ModernizeCodeTests(unittest.TestCase):
    def test_compound_assignments_are_not_split(self):
        cases = {
            "k+=1": "k += 1",
            "k *= 2": "k *= 2",
            "k-=1": "k -= 1",
            "k /= 2": "k /= 2",
            "k %= 2": "k %= 2",
            "k <<= 1": "k <<= 1",
            "k >>= 1": "k >>= 1",
            "k **= 2": "k **= 2",
            "k &&= 2": "k &&= 2",
            "k ||= 2": "k ||= 2",
        }
        for source, expected in cases.items():
            with self.subTest(source=source):
                self.assertEqual(modernize.normalize_code(source), expected)

    def test_ordinary_assignment_still_gets_spaces(self):
        self.assertEqual(modernize.normalize_code("kfreq=440"), "kfreq = 440")
        self.assertEqual(modernize.normalize_code("k = 440"), "k = 440")

    def test_assignments_are_aligned_only_for_small_length_gaps(self):
        def fixed(body):
            text = (
                "<CsoundSynthesizer>\n"
                "<CsInstruments>\n" + body +
                "</CsInstruments>\n"
                "<CsScore>\ne\n</CsScore>\n"
                "</CsoundSynthesizer>\n"
            )
            return modernize.fix_text(text)

        wide = fixed("k = 1\nkLong = 2\n")
        self.assertIn("k = 1\nkLong = 2", wide)

        close = fixed("kk = 1\nkkk = 2\nkkkk = 3\n")
        self.assertIn("kk   = 1\nkkk  = 2\nkkkk = 3", close)

    def test_option_values_are_left_alone(self):
        for source in ("--myoption=foo", "-+rtaudio=alsa",
                       "--env:FOO=bar", "--myoption=foo=bar"):
            with self.subTest(source=source):
                self.assertEqual(modernize.normalize_code(source), source)

    def test_long_trailing_comment_is_moved_above_and_wrapped(self):
        comment = "word " * 20
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "asig opcode 0.1, 0.5 ; " + comment.strip() + "\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text)
        lines = fixed.splitlines()
        code_pos = next(pos for pos, line in enumerate(lines)
                        if "asig opcode" in line)
        self.assertNotIn(";", lines[code_pos])
        self.assertGreaterEqual(code_pos, 2)  # wrapped above, not inline
        self.assertTrue(any("word" in line for line in lines[:code_pos]))

    def test_short_trailing_comment_stays_inline(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "asig opcode 0.1, 0.5 ; short comment\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text)
        self.assertIn("asig opcode 0.1, 0.5  ; short comment", fixed)

    def test_outs_is_written_as_out(self):
        cases = {
            "outs asig1, asig2": "out(asig1, asig2)",
            "outs(asig1, asig2)": "out(asig1, asig2)",
            "outs (asig1, asig2)": "out(asig1, asig2)",
            "outs (asig1), (asig2)": "out((asig1), (asig2))",
        }
        for source, expected in cases.items():
            with self.subTest(source=source):
                self.assertEqual(
                    modernize.replace_outs_code(
                        modernize.normalize_code(source)), expected)

    def test_outs_replacement_preserves_trailing_comment(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "outs asig1, asig2 ; stereo output\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text)
        self.assertIn("out(asig1, asig2)  ; stereo output", fixed)

    def test_legacy_print_calls_are_modernized(self):
        cases = {
            'printf "x=%d", 1, kval': 'printsk("x=%d", kval)',
            'printf("x=%d", 1, kval)': 'printsk("x=%d", kval)',
            'printf_i "x=%d", 1, ival': 'prints("x=%d", ival)',
            'printf_i("x=%d", 1, ival)': 'prints("x=%d", ival)',
        }
        for source, expected in cases.items():
            with self.subTest(source=source):
                self.assertEqual(
                    modernize.replace_legacy_calls(
                        modernize.normalize_code(source)), expected)

    def test_fillarray_assignment_becomes_array_literal(self):
        cases = {
            'arr = fillarray(1, 2, 3)': 'arr = [1, 2, 3]',
            'arr = fillarray 1, 2, 3': 'arr = [1, 2, 3]',
            'arr fillarray 1, 2, 3': 'arr = [1, 2, 3]',
        }
        for source, expected in cases.items():
            with self.subTest(source=source):
                self.assertEqual(
                    modernize.replace_legacy_calls(
                        modernize.normalize_code(source)), expected)

    def test_exit_event_calls_become_schedule(self):
        cases = {
            'event_i "i", "exit", 0, 0': 'schedule("exit", 0, 0)',
            'event_i("i", "exit", 0, 0)': 'schedule("exit", 0, 0)',
            'event "i", "exit", 0, 0': 'schedulek("exit", 0, 0)',
            'event("i", "exit", 0, 0)': 'schedulek("exit", 0, 0)',
        }
        for source, expected in cases.items():
            with self.subTest(source=source):
                self.assertEqual(
                    modernize.replace_legacy_calls(
                        modernize.normalize_code(source)), expected)

    def test_legacy_rules_leave_other_calls_alone(self):
        # puts must stay as it is: println prints on every control cycle.
        self.assertIsNone(modernize.replace_legacy_calls(
            modernize.normalize_code('puts "x", 1')))
        self.assertIsNone(modernize.replace_legacy_calls(
            modernize.normalize_code('puts("x", 1)')))
        self.assertIsNone(modernize.replace_legacy_calls(
            modernize.normalize_code('printf "x", 2, kval')))
        self.assertEqual(
            modernize.replace_legacy_calls(
                modernize.normalize_code('event "i", "instr", 1, 2')),
            'schedulek("instr", 1, 2)')

    def test_legacy_rules_are_applied_by_fix_text(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            'puts "hello", 1\n'
            "arr = fillarray(1, 2, 3)\n"
            'event_i "i", "exit", 0, 0\n'
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text)
        self.assertIn('puts "hello", 1', fixed)
        self.assertNotIn('println("hello")', fixed)
        self.assertIn("arr = [1, 2, 3]", fixed)
        self.assertIn('schedule("exit", 0, 0)', fixed)

    def test_chnget_option_converts_invalue_and_outvalue(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "kval invalue \"freq\"\n"
            "outvalue \"freq\", kval\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, chnget=True)
        self.assertIn('kval chnget "freq"', fixed)
        self.assertIn('chnset kval, "freq"', fixed)

    def test_chnget_option_uses_new_syntax(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "kval invalue \"freq\"\n"
            "outvalue \"freq\", kval\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, chnget=True, new_syntax=True)
        self.assertIn('kval = chnget("freq")', fixed)
        self.assertIn('chnset(kval, "freq")', fixed)

    def test_chnget_option_keeps_outvalue_with_slash(self):
        code = modernize.normalize_code('outvalue "knob/color", kval')
        self.assertIsNone(modernize.replace_chnget_code(code, False))
        self.assertIsNone(modernize.replace_chnget_code(code, True))

    def test_chnget_is_opt_in(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "kval invalue \"freq\"\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        self.assertIn("invalue", modernize.fix_text(text))

    def test_multiline_comment_is_not_rewritten(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "/*\n"
            "outs a, b\n"
            "kval invalue \"freq\"\n"
            "outvalue \"slashed/chan\", kValue\n"
            "*/\n"
            "instr 1\n"
            "kval invalue \"freq\"\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, chnget=True, new_syntax=True)
        self.assertIn('outs a, b\nkval invalue "freq"', fixed)
        self.assertIn('kval = chnget("freq")', fixed)

    def test_multiline_string_is_not_rewritten(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "S = {{\n"
            "outs a, b\n"
            "kval invalue \"freq\"\n"
            "outvalue \"slashed/chan\", kValue\n"
            "}}\n"
            "kval invalue \"freq\"\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, chnget=True, new_syntax=True)
        self.assertIn('outs a, b\nkval invalue "freq"', fixed)
        self.assertIn('kval = chnget("freq")', fixed)

    def test_string_contents_are_not_rewritten(self):
        self.assertEqual(
            modernize.normalize_code('S="a  b"'), 'S = "a  b"')
        self.assertEqual(
            modernize.normalize_code('chnget("a  b")'),
            'chnget("a  b")')
        self.assertEqual(
            modernize.normalize_code('prints "outs a, b"'),
            'prints "outs a, b"')

    def test_line_comments_are_not_rewritten(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kval invalue \"freq\" ; outs a, b\n"
            "// invalue \"other\"\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, chnget=True, new_syntax=True)
        self.assertIn('kval = chnget("freq")  ; outs a, b', fixed)
        self.assertIn('// invalue "other"', fixed)

    def test_new_udos_converts_signature_and_removes_xin(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "opcode foo,kk,k\n"
            "  kvar1, kvar2 xin\n"
            "  xout kvar1, kvar2\n"
            "endop\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, new_udos=True)
        self.assertIn("opcode foo(kvar1:k, kvar2:k):k", fixed)
        self.assertNotIn("xin", fixed)

    def test_new_udos_handles_arrays_and_no_output(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "opcode Foo, 0, i[]\n"
            "  arr:i[] xin\n"
            "endop\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, new_udos=True)
        self.assertIn("opcode Foo(arr:i[]):()", fixed)
        self.assertNotIn("xin", fixed)

    def test_new_udos_moves_array_brackets_to_the_type(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "opcode FirstEl, k, k[]\n"
            "  kArr[] xin\n"
            "  kOut = kArr[0]\n"
            "  xout kOut\n"
            "endop\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, new_udos=True)
        self.assertIn("opcode FirstEl(kArr:k[]):k", fixed)
        self.assertNotIn("xin", fixed)

    def test_new_udos_is_opt_in(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "opcode foo,k,kk\n"
            "  k1, k2 xin\n"
            "endop\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        self.assertIn("opcode foo, k, kk", modernize.fix_text(text))
        self.assertIn("opcode foo(k1:k, k2:k):k",
                      modernize.fix_text(text, new_udos=True))

    def test_new_syntax_converts_single_output_calls(self):
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        self.assertEqual(
            modernize.new_syntax_code(
                modernize.normalize_code("kFreq expon 100, 5, 1000"),
                {}, arities),
            "kFreq = expon(100, 5, 1000)")
        self.assertEqual(
            modernize.new_syntax_code(
                modernize.normalize_code("aOut oscili 0.2, kFreq, 1"),
                {}, arities),
            "aOut = oscili(0.2, kFreq, 1)")

    def test_new_syntax_leaves_multi_output_calls_alone(self):
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        self.assertIsNone(modernize.new_syntax_code(
            modernize.normalize_code("a1, a2 partikkel 1, 2"),
            {}, arities))

    def test_cs_options_region_is_untouched(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsOptions>\n"
            "--myoption=foo\n"
            "</CsOptions>\n"
            "<CsInstruments>\n"
            "k+=1\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text)
        self.assertIn("--myoption=foo", fixed)
        self.assertIn("k += 1", fixed)
        self.assertNotIn("+ =", fixed)

    def test_new_syntax_converts_statement_calls_without_outputs(self):
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        # What `apply_no_output_arities()` does from `csound --list-opcodes1`.
        arities["prints"] = {0}
        arities["out"] = {0}
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            '  prints "x=%d\\n", 1, 2\n'
            "  out a1, a2\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn('prints("x=%d\\n", 1, 2)', fixed)
        self.assertIn("out(a1, a2)", fixed)

    def test_new_syntax_leaves_value_opcodes_used_as_statements(self):
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "  ftgen 1, 0, 8, -2, 0, 1\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        # `ftgen` returns a table number; `ftgen(...)` alone is not a
        # statement, so this must stay in statement form.
        self.assertIn("ftgen 1, 0, 8, -2, 0, 1", fixed)
        self.assertNotIn("ftgen(", fixed)

    def test_parse_list_opcodes1_marks_opcodes_without_output(self):
        sample = (
            "prints      (null)      SN\n"
            "oscili      a           kki[]o\n"
            "turnoff     (null)      (null)\n"
            "oscili      k           kk\n"
            "mixed       (null)      i\n"
            "mixed       k           k\n"
        )
        self.assertEqual(modernize.parse_list_opcodes1(sample),
                         {"prints", "turnoff"})

    def test_new_syntax_skips_continued_statement(self):
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        self.assertIsNone(modernize.new_syntax_code(
            modernize.normalize_code("gifoo ftgen 0, 0, 4096, 10, 1, \\"),
            {}, arities))

    def test_new_syntax_converts_multiline_ftgen(self):
        table = (
            "gi1 ftgen 0, 0, 128, -2, 0, 1, 0.001, 0, 0, \\\n"
            "    0, 1.25, 0.001, 0, 0, \\\n"
            "       0, 1.5, 0.001, 0, 0, \\\n"
            "  -1, 5, -1, -1, -1\n"
        )
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            + table +
            "gi2 ftgen 0, 0, 128, -2, 0\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        # The first line gets the assignment and the opening parenthesis ...
        self.assertIn("gi1 = ftgen(0, 0, 128, -2, 0, 1, 0.001, 0, 0, \\\n",
                      fixed)
        # ... the continuation lines keep their text ...
        self.assertIn("    0, 1.25, 0.001, 0, 0, \\\n", fixed)
        self.assertIn("       0, 1.5, 0.001, 0, 0, \\\n", fixed)
        # ... and the closing parenthesis goes to the last line.
        self.assertIn("  -1, 5, -1, -1, -1)\n", fixed)
        self.assertIn("gi2 = ftgen(0, 0, 128, -2, 0)", fixed)

    def test_new_syntax_converts_implicit_multiline_ftgen(self):
        # Csound 7 continues the statement when a line ends with a comma, so
        # the whole table must be wrapped, not just its first line.
        table = (
            "gi1 ftgen 0, 0, 8, -2, 0, 1,\n"
            "    2, 3, 4,\n"
            "    5, 6, 7\n"
        )
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            + table +
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn("gi1 = ftgen(0, 0, 8, -2, 0, 1,\n", fixed)
        self.assertIn("    2, 3, 4,\n", fixed)
        self.assertIn("    5, 6, 7)\n", fixed)

    def test_implicit_multiline_array_is_wrapped(self):
        block = (
            "iarr array 1, 2, 3,\n"
            "    4, 5, 6\n"
        )
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            + block +
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn("iarr = array(1, 2, 3,\n", fixed)
        self.assertIn("    4, 5, 6)\n", fixed)

    def test_implicit_operator_continuation_is_left_alone(self):
        block = "k1 = 1 +\n    2\n"
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            + block +
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn(block, fixed)

    def test_multiline_call_keeps_comment_on_last_line(self):
        block = (
            "gi1 ftgen 0, 0, 8, -2, 0, \\\n"
            "      1, 2, 3 ; table data\n"
        )
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            + block +
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn("gi1 = ftgen(0, 0, 8, -2, 0, \\\n", fixed)
        self.assertIn("      1, 2, 3) ; table data\n", fixed)

    def test_continued_multi_output_call_is_left_alone(self):
        block = (
            "  a1, a2 reverbsc 0.5, \\\n"
            "        8000, 0.6, 0.4\n"
        )
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            + block +
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn(block, fixed)

    def test_continuation_lines_inside_instr_are_converted(self):
        block = (
            "  gifoo ftgen 0, 0, 8, -2, 0, \\\n"
            "        1, 2, 3, \\\n"
            "                 4, 5\n"
        )
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "  k1 oscili 1, 440, 1\n"
            + block +
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        arities = modernize.load_opcode_arities(modernize.OPCODES_XML)
        fixed = modernize.fix_text(text, new_syntax=True,
                                   opcode_arities=arities)
        self.assertIn("  gifoo = ftgen(0, 0, 8, -2, 0, \\\n", fixed)
        self.assertIn("        1, 2, 3, \\\n", fixed)
        self.assertIn("                 4, 5)\n", fixed)
        self.assertIn("k1 = oscili(1, 440, 1)", fixed)


    def test_vars_renames_declarations_and_uses(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kFoo = chnget(\"freq\")\n"
            "aSignal = oscili(0.2, kFoo)\n"
            "out(aSignal, aSignal)\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertIn("foo:k", fixed)
        self.assertIn("chnget:k(\"freq\")", fixed)
        self.assertIn("signal:a = oscili(0.2, foo)", fixed)
        self.assertIn("out(signal, signal)", fixed)

    def test_vars_is_scoped_per_instrument(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kFoo = 1\n"
            "endin\n"
            "instr 2\n"
            "kFoo = 2\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertEqual(fixed.count("foo:k ="), 2)
        self.assertNotIn("kFoo", fixed)

    def test_vars_converts_globals_file_wide(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "gkLevel = chnget(\"level\")\n"
            "instr 1\n"
            "gkLevel = 1\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertIn("level@global:k = chnget:k(\"level\")", fixed)
        self.assertIn("level = 1", fixed)
        self.assertNotIn("gkLevel", fixed)

    def test_vars_converts_strings_and_arrays(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "Sname = \"hello\"\n"
            "kArr[] init 3\n"
            "kVal = kArr[0]\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertIn("name:S = \"hello\"", fixed)
        self.assertIn("arr:k[]", fixed)
        self.assertIn("val:k = arr[0]", fixed)

    def test_vars_leaves_header_settings_and_opcode_names_alone(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "sr = 44100\n"
            "ksmps = 64\n"
            "instr 1\n"
            "kOut = init(0)\n"
            "out(kOut, kOut)\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertIn("sr", fixed)
        self.assertIn("44100", fixed)
        self.assertIn("ksmps = 64", fixed)
        self.assertIn("kOut = init(0)", fixed)
        self.assertIn("out(kOut, kOut)", fixed)

    def test_vars_updates_xin_declarations_without_duplication(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "opcode Foo, k, kk\n"
            "  kLeft, kRight xin\n"
            "  kSum = kLeft + kRight\n"
            "  xout kSum\n"
            "endop\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertIn("left:k, right:k xin", fixed)
        self.assertIn("sum:k = left + right", fixed)
        self.assertNotIn("kLeft", fixed)

    def test_vars_allows_name_of_unused_opcode(self):
        # `lfo` is an opcode, but it is not called here, so `kLfo` is safe.
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kLfo = oscili(50, 3)\n"
            "aSaw = vco2(0.2, 150 + kLfo)\n"
            "out(aSaw, aSaw)\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True,
                                   opcode_arities=modernize.load_opcode_arities(
                                       modernize.OPCODES_XML))
        self.assertIn("lfo:k = oscili(50, 3)", fixed)
        self.assertIn("saw:a = vco2(0.2, 150 + lfo)", fixed)

    def test_vars_declares_each_variable_once_per_instrument(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kFoo = 1\n"
            "kFoo = 2\n"
            "aSig = 3\n"
            "aSig = 4\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertEqual(fixed.count("foo:k"), 1)
        self.assertEqual(fixed.count("sig:a"), 1)
        self.assertRegex(fixed, r"foo\s+= 2")
        self.assertRegex(fixed, r"sig\s+= 4")

    def test_vars_collapses_existing_typed_declarations(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "foo:k = 1\n"
            "foo:k = 2\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertEqual(fixed.count("foo:k"), 1)
        self.assertRegex(fixed, r"foo\s+= 2")

    def test_vars_handles_typed_and_prefixed_declarations_in_order(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kFoo = 1\n"
            "foo:k = 2\n"
            "endin\n"
            "instr 2\n"
            "bar:k = 1\n"
            "kBar = 2\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertEqual(fixed.count("foo:k"), 1)
        self.assertRegex(fixed, r"foo\s+= 2")
        self.assertEqual(fixed.count("bar:k"), 1)
        self.assertRegex(fixed, r"bar\s+= 2")

    def test_vars_declares_globals_once_across_instruments(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "gkLevel = 1\n"
            "instr 1\n"
            "gkLevel = 2\n"
            "level@global:k = 3\n"
            "endin\n"
            "instr 2\n"
            "level@global:k = 4\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertEqual(fixed.count("level@global:k"), 1)
        self.assertRegex(fixed, r"level\s+= 2")
        self.assertRegex(fixed, r"level\s+= 3")
        self.assertRegex(fixed, r"level\s+= 4")

    def test_vars_declares_array_only_once(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kArr[] init 3\n"
            "arr:k[] = [1, 2, 3]\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertEqual(fixed.count("arr:k[]"), 1)
        self.assertRegex(fixed, r"arr\s+= \[1, 2, 3\]")

    def test_vars_only_converts_ak_is_prefixes(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "fFoo = 1\n"
            "pBar = 2\n"
            "kGood = 3\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        fixed = modernize.fix_text(text, vars=True)
        self.assertRegex(fixed, r"fFoo\s+= 1")
        self.assertRegex(fixed, r"pBar\s+= 2")
        self.assertIn("good:k = 3", fixed)

    def test_vars_is_opt_in(self):
        text = (
            "<CsoundSynthesizer>\n"
            "<CsInstruments>\n"
            "instr 1\n"
            "kFoo = 1\n"
            "endin\n"
            "</CsInstruments>\n"
            "</CsoundSynthesizer>\n"
        )
        self.assertIn("kFoo = 1", modernize.fix_text(text))


if __name__ == "__main__":
    unittest.main()
