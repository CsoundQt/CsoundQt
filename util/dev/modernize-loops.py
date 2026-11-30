#!/usr/bin/env python3

# Modernize the old counted-loop idioms in Csound source.
#
# The 2009-era examples use label/loop_lt loops:
#
#   indx = 0
# loop:
#   ...
#   loop_lt indx, 1, ftlen(ift), loop
#
# and occasionally a do-while written with igoto:
#
# loop:
#   ...
#   if condition igoto loop
#
# This script rewrites the counted loops as Csound 7 `for ... in [...]` loops
# (unit steps) or `while` loops (other steps), and the igoto loops as `while`
# loops. It only touches code sections (CsInstruments/CsScore, or a whole
# .orc/.sco file); the score, options and widget panel are preserved.
#
# The conversion is conservative: anything it does not understand (arbitrary
# gotos, labels reached from several places, unknown start values) is reported
# and left alone. No file is written unless --write is given, and --verify can
# run the original and converted CSD through Csound and compare their output.
# Counted loops are converted on the assumption that they run at least once;
# loop_lt is a do-while. An empty range would differ, so check unusual files.
#
# Usage:
#   util/dev/modernize-loops.py file.csd --diff
#   util/dev/modernize-loops.py file.csd --check
#   util/dev/modernize-loops.py file.csd --write --verify
#
# Igoto loops are do-while loops. By default they become an exact do-while
# using a small i-rate flag; --igoto=pretest uses a plain `while condition`
# instead (shorter, but the body must be valid to skip).

import argparse
import difflib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field


@dataclass(eq=False)
class Line:
    text: str
    removed: bool = False


@dataclass(eq=False)
class Loop:
    kind: str                 # loop_lt/le/gt/ge or igoto
    label_name: str
    label_line: Line
    terminator_line: Line
    var: str = ""
    step: str = ""
    end: str = ""
    cond: str = ""
    start: str = ""
    depth: int = 0
    label_comment: str = ""
    terminator_comment: str = ""
    flag_name: str = ""


@dataclass
class Options:
    igoto: str = "do-while"   # do-while or pretest
    keep_init: bool = False


@dataclass
class Report:
    converted: list = field(default_factory=list)
    removed_initializations: int = 0
    warnings: list = field(default_factory=list)
    errors: list = field(default_factory=list)
    unused_labels: list = field(default_factory=list)


def code_texts(raw_lines):
    """Return the code part of each line.

    Handles ; comments, /* ... */ comments and double-quoted strings. The
    returned text is only used for parsing; the original lines are kept for
    the output.
    """
    result = []
    in_block_comment = False
    for line in raw_lines:
        out = []
        quoted = False
        escaped = False
        index = 0
        while index < len(line):
            if in_block_comment:
                end = line.find("*/", index)
                if end < 0:
                    index = len(line)
                    break
                in_block_comment = False
                index = end + 2
                continue
            if quoted:
                char = line[index]
                out.append(char)
                if escaped:
                    escaped = False
                elif char == "\\":
                    escaped = True
                elif char == '"':
                    quoted = False
                index += 1
                continue
            if line.startswith("/*", index):
                in_block_comment = True
                index += 2
                continue
            char = line[index]
            if char == '"':
                quoted = True
                out.append(char)
            elif char == ";":
                break
            else:
                out.append(char)
            index += 1
        result.append("".join(out))
    return result


def strip_comment(line):
    """Return the code part of a single line (no block-comment state)."""
    return code_texts([line])[0]


def code_line_flags(lines):
    """Mark the lines that belong to Csound code.

    For a .csd only CsInstruments and CsScore contain code. A bare .orc/.sco
    has no section tags, so all lines are code.
    """
    has_sections = any(
        "<CsInstruments" in line or "<CsScore" in line for line in lines)
    if not has_sections:
        return [True] * len(lines)

    flags = [False] * len(lines)
    in_code = False
    for index, line in enumerate(lines):
        stripped = line.strip()
        if stripped.startswith(("<CsInstruments", "<CsScore")):
            in_code = True
            continue
        if stripped.startswith(("</CsInstruments", "</CsScore")):
            in_code = False
            continue
        flags[index] = in_code
    return flags


LABEL_RE = re.compile(r"^(\s*)([A-Za-z_]\w*):(\s*(;.*)?)$")
LOOP_RE = re.compile(
    r"^\s*loop_(lt|le|gt|ge)\s+([A-Za-z_]\w*)\s*,\s*([^,]+?)\s*,\s*"
    r"(.+?)\s*,\s*([A-Za-z_]\w*)\s*$")
IGOTO_RE = re.compile(r"^\s*if\s+(.+?)\s+igoto\s+([A-Za-z_]\w*)\s*$")
GOTO_RE = re.compile(r"\b(?:i|k)?goto\s+([A-Za-z_]\w*)\b")
ASSIGN_RE = r"^\s*{var}\s*(?:=|init)\s*(.+?)\s*$"


def scope_ids(lines, code_flags):
    """Give every opcode/instr block its own scope, for label lookup."""
    scopes = []
    current = 0
    next_scope = 1
    for index, line in enumerate(lines):
        code = strip_comment(line)
        if code_flags[index]:
            if re.match(r"^\s*(opcode|instr)\b", code):
                current = next_scope
                next_scope += 1
            elif re.match(r"^\s*(endop|endin)\b", code):
                current = 0
        scopes.append(current)
    return scopes


def unique_flag_name(text, used):
    candidate = "i_modernize_first"
    suffix = 2
    while (candidate in used
           or re.search(r"\b" + re.escape(candidate) + r"\b", text)):
        candidate = f"i_modernize_first_{suffix}"
        suffix += 1
    used.add(candidate)
    return candidate


def last_index_for_exclusive(end):
    if re.fullmatch(r"-?\d+", end):
        return str(int(end) - 1)
    return f"({end})-1"


def transform(text, options):
    """Return (new_text, Report). Raises nothing on unconvertible code."""
    lines = [Line(line) for line in text.split("\n")]
    report = Report()
    raw_lines = [line.text for line in lines]
    code_flags = code_line_flags(raw_lines)
    code_lines = code_texts(raw_lines)
    scopes = scope_ids(raw_lines, code_flags)

    labels = {}   # (scope, name) -> (line index, Line)
    for index, line in enumerate(lines):
        if not code_flags[index]:
            continue
        code = code_lines[index]
        match = LABEL_RE.match(code)
        if match:
            key = (scopes[index], match.group(2))
            if key in labels:
                report.errors.append(
                    f"line {index + 1}: duplicate label {match.group(2)}")
                continue
            labels[key] = (index, line)

    # Find loop terminators and their labels.
    loops = []
    label_terminators = {}  # (scope, name) -> list[Loop]
    goto_refs = []          # (index, target name, is_igoto)
    for index, line in enumerate(lines):
        if not code_flags[index]:
            continue
        code = code_lines[index]
        loop_match = LOOP_RE.match(code)
        if loop_match:
            op, var, step, end, label_name = loop_match.groups()
            key = (scopes[index], label_name)
            if key not in labels:
                report.errors.append(
                    f"line {index + 1}: no label {label_name} for "
                    f"loop_{op}")
                continue
            label_index, label_line = labels[key]
            loop = Loop(
                kind="loop_" + op, label_name=label_name,
                label_line=label_line, terminator_line=line,
                var=var, step=step, end=end)
            loops.append(loop)
            label_terminators.setdefault(key, []).append(loop)
            continue
        igoto_match = IGOTO_RE.match(code)
        if igoto_match:
            cond, label_name = igoto_match.groups()
            key = (scopes[index], label_name)
            if key not in labels:
                report.errors.append(
                    f"line {index + 1}: no label {label_name} for igoto")
                continue
            label_index, label_line = labels[key]
            loop = Loop(
                kind="igoto", label_name=label_name,
                label_line=label_line, terminator_line=line, cond=cond)
            loops.append(loop)
            label_terminators.setdefault(key, []).append(loop)
            goto_refs.append((index, scopes[index], label_name, True))
            continue
        for goto_match in GOTO_RE.finditer(code):
            goto_refs.append(
                (index, scopes[index], goto_match.group(1), False))

    # A label must be the target of exactly one loop instruction, and no
    # other goto may land on it.
    for key, terminators in label_terminators.items():
        if len(terminators) > 1:
            report.errors.append(
                f"label {key[1]}: reached by more than one loop instruction")
    for key, (label_index, _label_line) in labels.items():
        refs = [ref for ref in goto_refs
                if ref[1] == key[0] and ref[2] == key[1]]
        terminators = label_terminators.get(key, [])
        igoto_terminators = [t for t in terminators if t.kind == "igoto"]
        for ref_index, _scope, _target, is_igoto in refs:
            if is_igoto and any(t.terminator_line is lines[ref_index]
                                for t in igoto_terminators):
                continue
            report.errors.append(
                f"line {ref_index + 1}: goto to {key[1]} is not a simple "
                f"loop; left alone")
        if not terminators and not refs:
            report.unused_labels.append(key[1])
    for ref_index, ref_scope, ref_name, is_igoto in goto_refs:
        if (ref_scope, ref_name) not in labels:
            report.errors.append(
                f"line {ref_index + 1}: goto to undefined label {ref_name}")

    # Determine the nesting depth from the source ranges.
    ranges = []
    for loop in loops:
        label_index = lines.index(loop.label_line)
        term_index = lines.index(loop.terminator_line)
        ranges.append((label_index, term_index))
    for loop in loops:
        label_index = lines.index(loop.label_line)
        loop.depth = sum(
            1 for other, (start, end) in zip(loops, ranges)
            if other is not loop and start < label_index < end)

    # Refuse loops that do not have a known start value.
    for loop in loops:
        if loop.kind == "igoto":
            continue
        label_index = lines.index(loop.label_line)
        scope = scopes[label_index]
        assignment = re.compile(ASSIGN_RE.format(var=re.escape(loop.var)))
        for index in range(label_index - 1, -1, -1):
            if scopes[index] != scope:
                break
            if not code_flags[index]:
                continue
            match = assignment.match(code_lines[index])
            if match:
                loop.start = match.group(1).strip()
                break
        if not loop.start:
            report.errors.append(
                f"line {label_index + 1}: cannot find the start value of "
                f"{loop.var} for {loop.kind}")

    if report.errors:
        return text, report

    # Transform from the outside in, so nested loop bodies receive the outer
    # indentation first and the inner loop can then set its own indentation.
    used_flags = set()
    for loop in sorted(loops, key=lambda item: lines.index(item.label_line)):
        label_index = lines.index(loop.label_line)
        term_index = lines.index(loop.terminator_line)
        indent = " " * (2 + 2 * loop.depth)
        original_label = loop.label_line.text
        if ";" in original_label:
            loop.label_comment = (
                "  ; " + original_label.split(";", 1)[1].strip())
        if ";" in loop.terminator_line.text:
            loop.terminator_comment = (
                "  ; " + loop.terminator_line.text.split(";", 1)[1].strip())

        # Shift the body by one level. Empty lines stay empty.
        for line in lines[label_index + 1:term_index]:
            if line.text.strip():
                line.text = "  " + line.text

        uses_for = False
        if loop.kind in ("loop_lt", "loop_le"):
            if re.fullmatch(r"1", loop.step):
                uses_for = True
                last = (last_index_for_exclusive(loop.end)
                        if loop.kind == "loop_lt" else loop.end)
                header = (f"{indent}for {loop.var} in "
                          f"[{loop.start} ... {last}] do")
            else:
                condition = "<=" if loop.kind == "loop_le" else "<"
                header = (f"{indent}while {loop.var} {condition} "
                          f"{loop.end} do")
        elif loop.kind in ("loop_gt", "loop_ge"):
            condition = ">=" if loop.kind == "loop_ge" else ">"
            header = f"{indent}while {loop.var} {condition} {loop.end} do"
        else:  # igoto
            if options.igoto == "pretest":
                report.warnings.append(
                    f"line {term_index + 1}: igoto converted to a pre-test "
                    f"while; variables used in its condition must already be "
                    f"defined")
                header = f"{indent}while {loop.cond} do"
            else:
                loop.flag_name = unique_flag_name(text, used_flags)
                header = f"{indent}while {loop.flag_name} == 1 do"

        loop.label_line.text = header + loop.label_comment

        if loop.kind == "igoto":
            if options.igoto == "pretest":
                loop.terminator_line.text = (
                    f"{indent}od" + loop.terminator_comment)
            else:
                # Exact do-while: run once, then set the flag from the old
                # igoto condition at the bottom of the body.
                loop.terminator_line.text = (
                    f"{indent}  {loop.flag_name} = ({loop.cond}) ? 1 : 0")
                loop.terminator_line.removed = False
                flag_line = Line(f"{indent}{loop.flag_name} = 1")
                label_index = lines.index(loop.label_line)
                lines.insert(label_index, flag_line)
                term_index = lines.index(loop.terminator_line)
                lines.insert(term_index + 1, Line(f"{indent}od"))
        elif uses_for:
            loop.terminator_line.text = f"{indent}od" + loop.terminator_comment
        else:
            loop.terminator_line.text = (
                f"{indent}  {loop.var} += {loop.step}"
                + loop.terminator_comment)
            term_index = lines.index(loop.terminator_line)
            lines.insert(term_index + 1, Line(f"{indent}od"))

        report.converted.append(loop)

    # Remove the initialization line that only seeded a for loop when it is
    # directly above the new header.
    if not options.keep_init:
        for loop in report.converted:
            if not loop.label_line.text.lstrip().startswith("for "):
                continue
            label_index = lines.index(loop.label_line)
            previous = label_index - 1
            while previous >= 0 and not lines[previous].text.strip():
                previous -= 1
            if previous < 0:
                continue
            assignment = re.compile(
                ASSIGN_RE.format(var=re.escape(loop.var))).match(
                    strip_comment(lines[previous].text))
            if assignment:
                # Do not remove a line from outside the loop body.
                lines[previous].removed = True
                report.removed_initializations += 1

    result = "\n".join(line.text for line in lines if not line.removed)
    return result, report


def run_csound(csound, path, timeout):
    command = [csound, "-n", "-d", "-m0", path]
    return subprocess.run(
        command, capture_output=True, text=True, errors="replace",
        timeout=timeout, check=False)


def verify_with_csound(csound, original, converted, suffix, timeout):
    directory = tempfile.mkdtemp(prefix="csoundqt-modernize-")
    path = os.path.join(directory, "document" + suffix)
    try:
        with open(path, "w", encoding="utf-8") as file:
            file.write(original)
        before = run_csound(csound, path, timeout)
        with open(path, "w", encoding="utf-8") as file:
            file.write(converted)
        after = run_csound(csound, path, timeout)
        return (
            before.returncode == after.returncode
            and before.stdout == after.stdout
            and before.stderr == after.stderr,
            before,
            after,
        )
    finally:
        shutil.rmtree(directory, ignore_errors=True)


def format_report(report):
    lines = []
    if report.converted:
        by_kind = {}
        for loop in report.converted:
            by_kind[loop.kind] = by_kind.get(loop.kind, 0) + 1
        summary = ", ".join(f"{kind}: {count}"
                            for kind, count in sorted(by_kind.items()))
        lines.append(f"Converted {len(report.converted)} loops ({summary}).")
    if report.removed_initializations:
        lines.append(f"Removed {report.removed_initializations} redundant "
                     f"initialisations.")
    for label in report.unused_labels:
        lines.append(f"warning: label {label} is unused; left in place.")
    for warning in report.warnings:
        lines.append(f"warning: {warning}")
    for error in report.errors:
        lines.append(f"error: {error}")
    return lines


def main():
    parser = argparse.ArgumentParser(
        description="Rewrite old loop_lt/igoto loops as Csound 7 for/while "
                    "loops.")
    parser.add_argument("file", help="CSD, ORC or SCO file")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--diff", action="store_true",
                      help="show the unified diff, do not write")
    mode.add_argument("--check", action="store_true",
                      help="exit 1 if a conversion would change the file")
    mode.add_argument("--write", action="store_true",
                      help="write the converted file in place")
    parser.add_argument("--igoto", choices=("do-while", "pretest"),
                        default="do-while",
                        help="convert igoto loops to an exact do-while "
                             "(default) or to a plain while")
    parser.add_argument("--keep-init", action="store_true",
                        help="keep the counter initialisation above for loops")
    parser.add_argument("--verify", action="store_true",
                        help="run Csound before/after and compare the output")
    parser.add_argument("--csound", default=os.environ.get("CSOUND", "csound"),
                        help="Csound executable for --verify")
    parser.add_argument("--timeout", type=int, default=60,
                        help="seconds allowed for each --verify run")
    args = parser.parse_args()

    try:
        with open(args.file, encoding="utf-8") as file:
            original = file.read()
    except OSError as error:
        print(f"error: cannot read {args.file}: {error}", file=sys.stderr)
        return 2

    converted, report = transform(original, Options(
        igoto=args.igoto, keep_init=args.keep_init))

    for line in format_report(report):
        print(line)
    if report.errors:
        return 2

    changed = converted != original
    if args.check:
        return 1 if changed else 0
    if args.diff:
        if changed:
            sys.stdout.writelines(difflib.unified_diff(
                original.splitlines(keepends=True),
                converted.splitlines(keepends=True),
                fromfile=args.file, tofile=args.file + " (modernized)"))
        return 0
    if not args.write:
        if changed:
            print("Use --diff to inspect the changes or --write to apply them.")
        return 1 if changed else 0

    if args.verify:
        if not shutil.which(args.csound) and not os.path.isfile(args.csound):
            print(f"error: Csound executable not found: {args.csound}",
                  file=sys.stderr)
            return 2
        try:
            same, before, after = verify_with_csound(
                args.csound, original, converted,
                os.path.splitext(args.file)[1] or ".csd", args.timeout)
        except (OSError, subprocess.SubprocessError) as error:
            print(f"error: Csound verification failed: {error}",
                  file=sys.stderr)
            return 2
        if not same:
            print("error: Csound output differs before and after conversion; "
                  "the file was not written.", file=sys.stderr)
            if before.stdout != after.stdout:
                sys.stderr.writelines(difflib.unified_diff(
                    before.stdout.splitlines(keepends=True),
                    after.stdout.splitlines(keepends=True),
                    fromfile="before", tofile="after"))
            if before.stderr != after.stderr:
                sys.stderr.writelines(difflib.unified_diff(
                    before.stderr.splitlines(keepends=True),
                    after.stderr.splitlines(keepends=True),
                    fromfile="before stderr", tofile="after stderr"))
            return 3

    with open(args.file, "w", encoding="utf-8") as file:
        file.write(converted)
    print(f"Wrote {args.file}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
