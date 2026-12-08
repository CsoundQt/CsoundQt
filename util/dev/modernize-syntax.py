#!/usr/bin/env python3

# Modernize the Csound orchestra code inside .csd example files.
#
# Only lines strictly inside <CsInstruments>...</CsInstruments> are ever
# changed. Header prose, <CsOptions>, <CsScore>, every XML tag and
# everything after </CsoundSynthesizer> (widget panels etc.) is left
# byte-for-byte identical.
#
# Replacements only touch Csound code. String literals, `;`/`//` comments,
# `/* ... */` comments and `{{ ... }}` strings are protected, including
# when they span several lines.
#
# Transformations applied to the code region:
#   0. Structural indentation, inside <CsInstruments>/<CsScore> only: the
#      level changes solely on flow-control keywords (instr/opcode/if/
#      then/else/elseif/endif/for/while/until/do/od/switch/endsw/endin/
#      endop). Any other line (rireturn, outs, ...) is rendered at the
#      current level, except `<label>:` lines, which go to column 0 like
#      instr/opcode. Header prose, <CsOptions> and XML tags keep
#      their existing indentation.
#   1. Tabs expanded: leading tabs become 2 spaces each, all other tabs
#      become a single space. Runs of spaces in code (outside string
#      literals) collapse to one; `,`, `=`, `==`, `!=`, `<=`, `>=` get
#      single surrounding spaces (`kast` arithmetic is left alone).
#      Compound assignments such as `+=`, `*=` and `<<=` stay intact, and
#      `=` inside command-line options such as `--myoption=foo` is preserved.
#   1a. The stereo `outs` opcode is written as `out`:
#       `outs a, b` and `outs(a, b)` become `out(a, b)`.
#   1b. Legacy calls with a constant trigger are modernized:
#       `printf "x=%d", 1, k` -> `printsk("x=%d", k)`,
#       `printf_i "x=%d", 1, i` -> `prints("x=%d", i)`,
#       `arr = fillarray(1, 2)` -> `arr = [1, 2]`, and
#       `event_i "i", "exit", ...` / `event "i", "exit", ...` become
#       `schedule("exit", ...)` / `schedulek("exit", ...)`.
#   2. Comments that are (almost) entirely UPPERCASE become sentence case:
#      first letter (and first letter after `.`/`!`/`?`) uppercased, the rest
#      lowercased. Known acronyms (MIDI, GUI, LFO, FLTK, N.B.) keep their
#      capitals. Already mixed-case comments are left alone.
#   3. Consecutive lines of the form `<variable> <opcode> ...` sharing the
#      same opcode (second whitespace-separated token) get their variable
#      column padded so the opcodes line up. Control keywords (instr, if,
#      for, ...) never start a run. For assignment runs (`var = value`), the
#      `=` is only aligned when the shortest and longest left sides differ
#      by less than 4 characters.
#   4. A trailing comment longer than 92 characters, or one that would push
#      its line past ~90 columns, is moved above the code and wrapped to fit
#      instead.
#   5. Trailing `;` comments of consecutive commented code lines are aligned
#      in one column. If alignment would push a line past ~90 columns, that
#      comment is moved above instead (the ~90 limit wins over alignment).
#   6. Opt-in (--new-syntax): old-style single-output opcode calls
#      `kval opcode p1, p2` become `kval = opcode(p1, p2)` (array outputs
#      like `karr[] init 30` convert as well), and statement calls of
#      opcodes without a return value become `opcode(args)`
#      (`prints "x", kval` -> `prints("x", kval)`). Multi-output calls
#      (`a1, a2 opcode ...`, recognizable by the comma) and unknown
#      opcodes are left alone. Output arity comes from file-local
#      `opcode Name, outtypes, ...` definitions first, then src/opcodes.xml;
#      `csound --list-opcodes1` marks the opcodes that have no output.
#      A call whose arguments continue on the next lines (with a trailing
#      `\\` or, as Csound 7 allows, after a comma/operator) is converted in
#      place: the first line becomes
#      `var = op(args... \\` and the closing `)` is appended to the last
#      line. The continuation lines and their markers are left untouched.
#   7. Opt-in (--chnget): replace `var invalue "channel"` with
#      `var chnget "channel"` and `outvalue "channel", value` with
#      `chnset value, "channel"`. With --new-syntax, the functional forms
#      `var = chnget("channel")` and `chnset(value, "channel")` are used.
#      `outvalue` lines whose channel contains `/` are left unchanged.
#   8. Opt-in (--new-udos): rewrite old UDO declarations
#      `opcode Name, outtypes, intypes` as
#      `opcode Name(input:type, ...):outtypes` and remove their `xin` line.
#   9. Opt-in (--ksmps N): set the orchestra header assignment to
#      `ksmps = N`, adding it after the `sr` line when missing.
#  10. Opt-in (--vars): switch old prefix-typed variable names to Csound 7
#      suffix types, `kFoo` -> `foo:k`, `aSignal` -> `signal:a`,
#      `Sname` -> `name:S`, `gkLevel` -> `level@global:k`. Only the prefixes
#      a, k, i and S are variable types. A variable is declared once per
#      instrument (or UDO); every later occurrence uses the bare base name.
#      Globals are declared once for the whole file. This option implies
#      --new-syntax and --chnget. Polymorphic calls use the type where it is
#      needed, e.g. `foo:k = chnget:k("freq")`.
#
import argparse
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DEFAULT_PATHS = [os.path.join(REPO_ROOT, "src", "Examples",
                              "McCurdy Collection")]
OPCODES_XML = os.path.join(REPO_ROOT, "src", "opcodes.xml")

LINE_LIMIT = 90
# Do not line up `=` when the left-hand sides are too different in length.
ASSIGN_ALIGN_MAX_GAP = 3
# A trailing comment longer than this is moved above its code line. It is
# wrapped there if it does not fit in the line limit.
COMMENT_MOVE_LIMIT = 92
ACRONYMS = ["MIDI", "GUI", "LFO", "FLTK"]

# Double-quoted string literal, including escaped quotes.
STRING_SPLIT_RE = re.compile(r'("(?:\\.|[^"\\])*")')

# First tokens that never count as `<variable>` for rule 4.
SKIP_FIRST = {"instr", "endin", "opcode", "endop", "if", "then", "else",
              "endif", "elseif", "for", "od", "do", "while", "until",
              "switch", "case", "default", "endsw", "break", "continue",
              "return", "goto", "igoto", "kgoto"}

# Built-in Csound variables that must never be used as a converted base.
# `ksr` -> `sr:k` would shadow the sample rate, for example.
RESERVED_VARIABLES = {
    "sr", "kr", "ksmps", "nchnls", "nchnls_i", "0dbfs", "a4", "time",
}

# Keywords that close one block level (counted per occurrence).
CLOSERS = {"endin", "endop", "endif", "od", "endsw"}
# Keywords rendered one level above the current one, without net change.
DEDENT_SELF = {"else", "elseif"}
# Keywords that open a fresh top-level block.
TOP_OPEN = {"instr", "opcode"}
# A label starting a line: `<name>:` followed by space or end of code
# (flow keywords excluded on use). The lookahead keeps Csound 7 typed
# identifiers such as `indxs:i[]` from matching.
LABEL_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)\s*:(?=\s|$)")


def code_words(code):
    """Word tokens of code, ignoring double-quoted string literals."""
    chunks = STRING_SPLIT_RE.split(code)
    return re.findall(r"[A-Za-z_][A-Za-z0-9_]*", " ".join(chunks[0::2]))


def nonstring_code(code):
    """Code with double-quoted string literals removed (for `=` checks)."""
    return "".join(STRING_SPLIT_RE.split(code)[0::2])


def parse_list_opcodes1(text):
    """Names of opcodes without outputs from `csound --list-opcodes1`.

    Each line is `name output-types input-types`; `(null)` marks a missing
    output. An opcode with any value-returning signature is not included.
    """
    outputs = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) < 2:
            continue
        name, out = fields[0], fields[1]
        if not (name[0].isalpha() or name[0] == "_"):
            continue
        outputs.setdefault(name, set()).add(out)
    return {name for name, outs in outputs.items() if outs == {"(null)"}}


def load_no_output_opcodes(csound=None):
    """Ask Csound which opcodes return no value.

    Returns an empty set when csound cannot be run; statement-form calls are
    then left alone, as before.
    """
    csound = csound or os.environ.get("CSOUND", "csound")
    try:
        done = subprocess.run([csound, "--list-opcodes1"],
                              capture_output=True, timeout=60)
    except (OSError, subprocess.SubprocessError):
        return set()
    text = (done.stdout + done.stderr).decode("utf-8", "replace")
    return parse_list_opcodes1(text)


def apply_no_output_arities(opcode_arities, no_output):
    """Mark the opcodes Csound reports without outputs as arity 0."""
    for name in no_output:
        if name in opcode_arities:
            opcode_arities[name] = {0}


def load_opcode_arities(path):
    """Map opcode name -> set of output arities (0, 1 and/or 'multi').

    Arity comes from each <synopsis>: the text before <opcodename> holds
    the outputs. A single type token (including array types like `k[]`)
    counts as one output; commas, spaces, `...` or brackets mark several.
    An empty output slot followed by `(args)` is a functional-form
    synopsis such as `cpsoct(oct)`, which returns one value.
    """
    arities = {}
    tree = ET.parse(path)
    for synopsis in tree.getroot().iter("synopsis"):
        opcodename = synopsis.find("opcodename")
        if opcodename is None or not (opcodename.text or "").strip():
            continue
        name = opcodename.text.strip()
        before, after, seen = [], [], False
        if synopsis.text:
            before.append(synopsis.text)
        for child in synopsis:
            target = after if seen else before
            if child.tag == "opcodename":
                seen = True
                if child.tail:
                    after.append(child.tail)
            else:
                target.append("".join(child.itertext()))
                if child.tail:
                    target.append(child.tail)
        before_text, after_text = "".join(before), "".join(after)
        # An output slot is one value when it is a single name (optionally
        # typed and/or an array), with or without the trailing `=`. This also
        # covers old-style synopses such as "ares =", which used to be
        # mistaken for a multi-output call.
        single_output_re = re.compile(
            r"[A-Za-z_][A-Za-z0-9_]*"
            r"(?::[A-Za-z_][A-Za-z0-9_]*(?:\[\])?)?"
            r"(?:\[\])?")
        outs = set()
        if before_text.strip() == "":
            outs.add(1 if after_text.lstrip().startswith("(") else 0)
        else:
            for alt in before_text.split("|"):
                alt = alt.strip()
                if alt == "":
                    outs.add(0)
                    continue
                if alt.endswith("="):
                    alt = alt[:-1].strip()
                if single_output_re.fullmatch(alt):
                    outs.add(1)
                else:
                    outs.add("multi")
        arities.setdefault(name, set()).update(outs)
    return arities


def collect_udo_arities(text):
    """Map UDO name -> output count from `opcode Name, outtypes, ...`."""
    found = {}
    for line in text.splitlines():
        match = re.match(r"\s*opcode\s+([A-Za-z_][A-Za-z0-9_]*)\s*,\s*"
                         r"([^,;]*?)\s*(?:,|;|$)", line)
        if not match:
            continue
        outtypes = re.sub(r"[\s\[\]]", "", match.group(2))
        if outtypes in ("", "0"):
            found[match.group(1)] = 0
        elif re.fullmatch(r"[A-Za-z]+", outtypes):
            found[match.group(1)] = len(outtypes)
        # else: unparseable outtypes -> unknown, do not record
    return found


CALL_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*(?:\[\])*)\s+"
                     r"([A-Za-z_][A-Za-z0-9_]*)\b(.*)$", re.S)

# Old-style multi-output call: `a1, a2 opcode ...`.
MULTI_OUTPUT_CALL_RE = re.compile(
    r"^([A-Za-z_][A-Za-z0-9_]*(?:\s*,\s*[A-Za-z_][A-Za-z0-9_]*)+)\s+"
    r"([A-Za-z_][A-Za-z0-9_]*)\b")


def strip_outer_parens(args):
    """Drop one redundant surrounding paren pair: `(a+b)` -> `a+b`."""
    text = args.strip()
    if len(text) < 2 or not text.startswith("(") \
            or not text.endswith(")"):
        return text
    depth, in_string, match = 0, False, -1
    for pos, char in enumerate(text):
        if char == '"':
            in_string = not in_string
        elif not in_string:
            if char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
                if depth == 0:
                    match = pos
                    break
    if match == len(text) - 1:
        return text[1:-1].strip()
    return text


OUTS_RE = re.compile(r"^outs(?=\s|\()(.*)$", re.S)


def replace_outs_code(code):
    """Rule 1a: write the stereo `outs` opcode as `out`.

    Both the statement form (`outs a, b`) and the functional form
    (`outs(a, b)`) become `out(a, b)`. The rest of the line is preserved.
    """
    match = OUTS_RE.match(code)
    if not match:
        return None
    args = match.group(1).strip()
    if not args:
        return None
    # Drop one pair of parentheses only when it wraps the whole argument list
    # (`outs(a, b)`). Two separate groups, as in `outs (a), (b)`, must keep
    # their own parentheses and be wrapped as a whole.
    return "out(%s)" % strip_outer_parens(args)


def split_first_argument(text):
    """Split at the first comma outside strings and nested brackets."""
    depth = 0
    in_string = False
    escaped = False
    for pos, char in enumerate(text):
        if in_string:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                in_string = False
            continue
        if char == '"':
            in_string = True
        elif char in "([{":
            depth += 1
        elif char in ")]}":
            depth -= 1
        elif char == "," and depth == 0:
            return text[:pos].strip(), text[pos + 1:].strip()
    return text.strip(), None


def split_arguments(text):
    """Split a comma-separated argument list outside strings/brackets."""
    parts = []
    rest = text
    while rest is not None:
        first, rest = split_first_argument(rest)
        parts.append(first)
    return parts


def statement_call_args(code, name):
    """Return the argument list of `name ...` or `name(...)`, else None."""
    match = re.match(r"^%s(?=\s|\()(.*)$" % re.escape(name), code.strip(), re.S)
    if not match:
        return None
    return strip_outer_parens(match.group(1).strip())


PRINTF_RE = re.compile(r"^printf(?=\s|\()(.*)$", re.S)
PRINTF_I_RE = re.compile(r"^printf_i(?=\s|\()(.*)$", re.S)
EVENT_I_RE = re.compile(r"^event_i(?=\s|\()(.*)$", re.S)
EVENT_RE = re.compile(r"^event(?=\s|\()(.*)$", re.S)
FILLARRAY_ASSIGN_RE = re.compile(
    r"^(?P<lhs>[A-Za-z_][A-Za-z0-9_]*(?:\[\])?(?::[A-Za-z_][A-Za-z0-9_]*)?)\s*"
    r"=\s*fillarray\s*(?P<args>.*)$", re.S)
FILLARRAY_STATEMENT_RE = re.compile(
    r"^(?P<lhs>[A-Za-z_][A-Za-z0-9_]*(?:\[\])?)\s+fillarray\s+(?P<args>.*)$",
    re.S)


def replace_legacy_calls(code):
    """Rule 1b: modernize printing, fillarray and exit-event calls.

    Only calls with the constant trigger `1` are rewritten. Both statement
    form and functional form are accepted. `puts` is deliberately left alone:
    unlike println, it prints only once. Return None when nothing changes.
    """
    for pattern, new_name in ((PRINTF_I_RE, "prints"), (PRINTF_RE, "printsk")):
        match = pattern.match(code)
        if not match:
            continue
        args = split_arguments(strip_outer_parens(match.group(1).strip()))
        if len(args) >= 3 and QUOTED_STRING_RE.match(args[0]) and args[1] == "1":
            rest = ", ".join(args[2:])
            return "%s(%s, %s)" % (new_name, args[0], rest)

    match = FILLARRAY_ASSIGN_RE.match(code)
    if match and match.group("args").strip():
        args = strip_outer_parens(match.group("args").strip())
        return "%s = [%s]" % (match.group("lhs"), args)
    match = FILLARRAY_STATEMENT_RE.match(code)
    if match and match.group("args").strip():
        args = strip_outer_parens(match.group("args").strip())
        return "%s = [%s]" % (match.group("lhs"), args)

    for pattern, new_name in ((EVENT_I_RE, "schedule"), (EVENT_RE, "schedulek")):
        match = pattern.match(code)
        if not match:
            continue
        args = split_arguments(strip_outer_parens(match.group(1).strip()))
        if (len(args) >= 3 and QUOTED_STRING_RE.match(args[0]) and args[0] == '"i"'
                and QUOTED_STRING_RE.match(args[1])):
            rest = ", ".join(args[2:])
            return "%s(%s, %s)" % (new_name, args[1], rest)
    return None


INVALUE_RE = re.compile(
    r"^([A-Za-z_][A-Za-z0-9_]*(?:\[\])*)\s+invalue\s+"
    r'("(?:[^"\\]|\\.)*")$')
OUTVALUE_RE = re.compile(r"^outvalue\b(.*)$", re.S)
QUOTED_STRING_RE = re.compile(r'^"((?:[^"\\]|\\.)*)"$')


def replace_chnget_code(code, new_syntax):
    """Rule 7: replace invalue/outvalue with chnget/chnset."""
    match = INVALUE_RE.match(code)
    if match:
        var = match.group(1)
        channel = match.group(2)
        if new_syntax:
            return "%s = chnget(%s)" % (var, channel)
        return "%s chnget %s" % (var, channel)

    match = OUTVALUE_RE.match(code)
    if not match:
        return None
    args = match.group(1).strip()
    if not args:
        return None
    if args.startswith("(") and args.endswith(")"):
        args = args[1:-1].strip()
    channel_literal, value = split_first_argument(args)
    if value is None:
        return None
    channel_match = QUOTED_STRING_RE.match(channel_literal)
    if not channel_match:
        return None
    channel = channel_match.group(1)
    # A channel with a slash addresses a widget property, which chnset does
    # not handle the same way as outvalue.
    if "/" in channel:
        return None
    if new_syntax:
        return "chnset(%s, %s)" % (value, channel_literal)
    return "chnset %s, %s" % (value, channel_literal)


TYPE_CHARS = set("akiSpfxbwBOo")
# Only these are prefixes/types of actual Csound variables.  The remaining
# TYPE_CHARS are UDO signature types (`p`, `f`, `x`, ...), not variable
# prefixes: `plain` must not become `lain:p`.
VARIABLE_TYPE_CHARS = set("kaiS")


def parse_type_text(text):
    """Parse an old UDO type string such as `kk`, `a`, `i[]`."""
    text = text.strip().replace(" ", "")
    if text in ("", "0"):
        return []
    types = []
    pos = 0
    while pos < len(text):
        char = text[pos]
        if char not in TYPE_CHARS:
            return None
        type_name = char
        pos += 1
        if text[pos:pos + 2] == "[]":
            type_name += "[]"
            pos += 2
        types.append(type_name)
    return types


def type_from_name(name):
    """Infer a classic Csound type from a variable name, if possible."""
    suffix = ""
    base = name
    if base.endswith("[]"):
        base = base[:-2]
        suffix = "[]"
    if not base:
        return None
    if base[0] == "g" and len(base) > 1 and base[1] in VARIABLE_TYPE_CHARS:
        return base[1] + suffix
    if base[0] in VARIABLE_TYPE_CHARS:
        return base[0] + suffix
    return None


TYPED_NAME_RE = re.compile(
    r"^(?P<global>g)?(?P<type>[%s])(?P<base>[A-Za-z_][A-Za-z0-9_]*)"
    r"(?P<array>\[\])?$"
    % re.escape("".join(sorted(VARIABLE_TYPE_CHARS))))

NEW_TYPED_NAME_RE = re.compile(
    r"^(?P<base>[A-Za-z_][A-Za-z0-9_]*)"
    r"(?P<array>\[\])?"
    r"(?P<global>@global)?"
    r":(?P<type>[%s](?:\[\])?)$"
    % re.escape("".join(sorted(VARIABLE_TYPE_CHARS))))


def typed_name_info(name):
    """Return (old, declaration, base, type, is_global) for a prefixed name."""
    match = TYPED_NAME_RE.match(name)
    if not match:
        return None
    base = match.group("base")
    base = base[0].lower() + base[1:]
    type_name = match.group("type") + (match.group("array") or "")
    is_global = bool(match.group("global"))
    declaration = "%s%s:%s" % (base, "@global" if is_global else "", type_name)
    return name, declaration, base, type_name, is_global


def base_is_reserved(base, reserved):
    """True if `base` would shadow a built-in or a score parameter."""
    return base in reserved or re.fullmatch(r"p\d+", base) is not None


def modern_typed_info(name):
    """Parse an already-modern `base:k`, `base@global:k` or `base:k[]`."""
    match = NEW_TYPED_NAME_RE.match(name)
    if not match:
        return None
    base = match.group("base")
    type_name = match.group("type")
    if match.group("array") and not type_name.endswith("[]"):
        type_name += "[]"
    return base, type_name, bool(match.group("global"))


def plain_base(name):
    """Return (base, is_global) for an untyped/suffixed name, or None."""
    base = name
    is_global = False
    if base.endswith("@global"):
        base = base[:-len("@global")]
        is_global = True
    if base.endswith("[]"):
        base = base[:-2]
    if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", base):
        return None
    return base, is_global


def unique_base(base, used, reserved):
    """First free `base`, `base2`, `base3`, ... not in `used` or reserved."""
    candidate = base
    index = 2
    while candidate in used or base_is_reserved(candidate, reserved):
        candidate = "%s%d" % (base, index)
        index += 1
    return candidate


def mask_strings(code):
    """Return (masked_code, strings) with double-quoted literals hidden."""
    strings = []

    def hide(match):
        strings.append(match.group(0))
        return "\x02%d\x03" % (len(strings) - 1)

    masked = STRING_SPLIT_RE.sub(hide, code)
    return masked, strings


def unmask_strings(code, strings):
    for index, string in enumerate(strings):
        code = code.replace("\x02%d\x03" % index, string)
    return code


def assignment_lhs(code):
    """Leading output list of an assignment or old-style opcode call."""
    masked, _strings = mask_strings(code)
    if "=" in nonstring_code(code):
        pos = masked.find("=")
        if pos > 0:
            lhs = masked[:pos]
            if re.fullmatch(r"[A-Za-z0-9_\[\], \t]+", lhs):
                return [token.strip() for token in lhs.split(",")
                        if token.strip()]
    match = CALL_RE.match(masked)
    if match and match.group(1) not in SKIP_FIRST:
        return [match.group(1)]
    return []


def parse_xin_variables(text):
    """Return [(name, explicit_type_or_None)] from an `... xin` body."""
    variables = []
    for token in text.split(","):
        token = token.strip()
        if not token:
            continue
        explicit_type = None
        if ":" in token:
            name, type_text = token.split(":", 1)
            types = parse_type_text(type_text)
            if types is None or len(types) != 1:
                return None
            explicit_type = types[0]
        else:
            name = token
        name = name.strip()
        if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*(?:\[\])*", name):
            return None
        variables.append((name, explicit_type))
    return variables


OLD_UDO_RE = re.compile(
    r"^opcode\s+([A-Za-z_][A-Za-z0-9_]*)\s*,\s*([^,]*?)\s*,\s*(.*)$")
XIN_RE = re.compile(r"^(.*?)\bxin\b\s*$", re.S)


def udo_input(name, type_name):
    """`name:type` for a Csound 7 UDO signature.

    An old `kArr[] xin` declares the array through the variable name; the
    new syntax puts the brackets on the type instead (`kArr:k[]`).
    """
    if name.endswith("[]"):
        name = name[:-2]
        if not type_name.endswith("[]"):
            type_name += "[]"
    return "%s:%s" % (name, type_name)


def new_udo_code(records, index):
    """Convert one old UDO definition to the Csound 7 signature form.

    Return (new_opcode_code, xin_record_index), or (None, None) when the
    declaration is not an old-style UDO that can be converted safely.
    """
    record = records[index]
    match = OLD_UDO_RE.match(record["code"])
    if not match:
        return None, None
    name = match.group(1)
    out_types = parse_type_text(match.group(2))
    in_types = parse_type_text(match.group(3))
    if out_types is None or in_types is None:
        return None, None

    xin_index = None
    xin_variables = []
    for pos in range(index + 1, len(records)):
        candidate = records[pos]
        if candidate.get("protected") or candidate["tag"] is not None:
            continue
        code = candidate["code"]
        if not code:
            continue
        if re.match(r"^(endop|opcode|instr)\b", code):
            break
        xin_match = XIN_RE.match(code)
        if xin_match:
            parsed = parse_xin_variables(xin_match.group(1))
            if parsed is None:
                return None, None
            xin_index = pos
            xin_variables = parsed
            break

    names = [item[0] for item in xin_variables]
    explicit_types = [item[1] for item in xin_variables]

    if names:
        if len(in_types) != len(names):
            # Be liberal with the commonly mistaken `name, inputs, output`
            # order: if the input side matches the xin variables, use it.
            if len(out_types) == len(names) and len(in_types) == 1:
                in_types, out_types = out_types, in_types
            elif len(in_types) == 1:
                in_types = in_types * len(names)
            elif not in_types:
                inferred = [type_from_name(n) for n in names]
                if any(t is None for t in inferred):
                    return None, None
                in_types = inferred
            else:
                return None, None
        input_types = []
        for pos, name_ in enumerate(names):
            if explicit_types[pos] is not None:
                input_types.append(explicit_types[pos])
            elif pos < len(in_types):
                input_types.append(in_types[pos])
            else:
                inferred = type_from_name(name_)
                if inferred is None:
                    return None, None
                input_types.append(inferred)
    else:
        if in_types:
            return None, None
        input_types = []

    inputs = ", ".join(udo_input(name_, type_)
                       for name_, type_ in zip(names, input_types))
    if not out_types:
        outputs = "()"
    elif len(out_types) == 1:
        outputs = out_types[0]
    else:
        outputs = "(" + ", ".join(out_types) + ")"
    return "opcode %s(%s):%s" % (name, inputs, outputs), xin_index


STATEMENT_CALL_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)(.*)$", re.S)


def opcode_has_no_output(name, udo_arities, opcode_arities):
    """True when `name` is a known opcode that returns no value."""
    if name in udo_arities:
        return udo_arities[name] == 0
    if opcode_arities is not None:
        return opcode_arities.get(name) == {0}
    return False


def statement_call_code(code, udo_arities, opcode_arities):
    """Rewrite a no-output statement call as `opcode(args)`.

    Handles forms whose first argument is not an identifier, such as
    `prints "text", kval`; the CALL_RE form is handled in new_syntax_code.
    """
    statement = STATEMENT_CALL_RE.match(code)
    if not statement:
        return None
    name = statement.group(1)
    rest = statement.group(2).strip()
    if rest.startswith(":"):
        # A label (`turnon:`) is not a call, even when it looks like one.
        return None
    if name in SKIP_FIRST \
            or not opcode_has_no_output(name, udo_arities, opcode_arities):
        return None
    return "%s(%s)" % (name, strip_outer_parens(rest))


def new_syntax_code(code, udo_arities, opcode_arities):
    """Rewrite `kval opcode p1, p2` as `kval = opcode(p1, p2)`.

    Calls of opcodes without a return value are rewritten as statements:
    `prints "x", kval` becomes `prints("x", kval)` and `out a1, a2`
    becomes `out(a1, a2)`.

    Return the converted code, or None when the line must be left alone:
    already new syntax (any `=` outside strings), a control keyword, a
    multi-output call (`a1, a2 opcode ...`, which can never match CALL_RE
    because of the comma), an unknown opcode, a value-returning opcode used
    as a statement (its functional form needs an output), or a partial line
    that is continued on the next line.
    """
    if continues_statement(code):
        return None
    if "=" in nonstring_code(code):
        return None
    match = CALL_RE.match(code)
    if not match:
        return statement_call_code(code, udo_arities, opcode_arities)
    var, op, args = match.group(1), match.group(2), match.group(3).strip()
    if var in SKIP_FIRST or op in SKIP_FIRST:
        return None
    if opcode_has_no_output(var, udo_arities, opcode_arities):
        # `var` is the opcode, not an output variable: `out a1, a2`,
        # `printk 0, k1`, ... (CALL_RE matched because the first argument is
        # an identifier).
        return "%s(%s)" % (var, strip_outer_parens(code[len(var):].strip()))
    if var in udo_arities or (opcode_arities is not None
                              and var in opcode_arities):
        # A statement-form call of an opcode with outputs (or of unknown
        # arity) cannot be converted to a value assignment.
        return None
    arity = udo_arities.get(op)
    if arity is None and opcode_arities is not None:
        known = opcode_arities.get(op)
        arity = 1 if known is not None and 1 in known else None
    if arity != 1:
        return None
    return "%s = %s(%s)" % (var, op, strip_outer_parens(args))


def variable_scopes(records):
    """Unique scope id per instr/opcode block; 0 is global/header."""
    ids = []
    scope = 0
    next_scope = 1
    for record in records:
        if record.get("tag") is not None or record.get("protected"):
            ids.append(scope)
            continue
        words = code_words(record["code"]) if record["code"] else []
        first = words[0] if words else None
        if first in TOP_OPEN:
            scope = next_scope
            next_scope += 1
            ids.append(scope)
        elif first in ("endin", "endop"):
            ids.append(scope)
            scope = 0
        else:
            ids.append(scope)
    return ids


def declaration_names(code):
    """Old-typed output names declared on a line, or [] for other lines."""
    masked, _strings = mask_strings(code)
    xin = XIN_RE.match(code)
    if xin:
        parsed = parse_xin_variables(xin.group(1))
        return ([name for name, type_name in parsed if type_name is None]
                if parsed else [])
    if "=" not in nonstring_code(code):
        # Old-style multi-output call: `a1, a2 opcode ...`.
        multi = MULTI_OUTPUT_CALL_RE.match(masked)
        if multi:
            return [token.strip() for token in multi.group(1).split(",")
                    if token.strip()]
        # `kArr[] init 3` and `kVal init 0` are declarations too, but other
        # statement calls are not: their first word can be an opcode whose
        # name happens to start with a type letter.
        words = masked.split()
        if len(words) >= 2 and words[1] in ("init", "fillarray") \
                and (typed_name_info(words[0]) or modern_typed_info(words[0])):
            return [words[0]]
        return []
    pos = masked.find("=")
    if pos <= 0 or (pos + 1 < len(masked) and masked[pos + 1] == "=") \
            or masked[pos - 1] in "=!<>":
        return []
    lhs = masked[:pos]
    if not re.fullmatch(r"[A-Za-z0-9_\[\],@: \t]+", lhs):
        return []
    return [token.strip() for token in lhs.split(",") if token.strip()]


def opcode_names_in_use(records):
    """Opcode names actually called (functionally or as a statement)."""
    used = set()
    for record in records:
        if record.get("protected") or record["tag"] is not None \
                or not record["code"]:
            continue
        masked, _strings = mask_strings(record["code"])
        for match in re.finditer(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(",
                                 masked):
            used.add(match.group(1))
        words = code_words(masked)
        if words and "=" not in nonstring_code(record["code"]):
            used.add(words[0])
    return used


def convert_variables(records, reserved=()):
    """Rule 10: rewrite prefix-typed variables to Csound 7 suffix types.

    Only the first declaration of a name carries the type; later
    assignments use the bare base. Colliding bases get a numeric suffix,
    existing modern declarations are respected, and built-in names such as
    `sr` are left unchanged.
    """
    ids = variable_scopes(records)
    old_info = {}
    old_order = []
    first_decl = set()
    first_keys = set()
    existing_types = {}
    existing_plain = {}
    global_types = {}
    global_plain = set()
    # First occurrence of an already-typed declaration, per scope/global.
    modern_first = {}

    for index, (record, scope) in enumerate(zip(records, ids)):
        if record.get("protected") or record["tag"] is not None \
                or not record["code"]:
            continue
        for token in declaration_names(record["code"]):
            # A bare name that is already declared with a modern type must not
            # be reinterpreted as an old prefix-typed name (`arr` is not
            # `a` + `rr`).
            plain_candidate = plain_base(token)
            if plain_candidate:
                candidate_base, candidate_global = plain_candidate
                if candidate_global:
                    already_modern = candidate_base in global_types \
                        or candidate_base in global_plain
                else:
                    already_modern = candidate_base in existing_types.get(scope, {}) \
                        or candidate_base in existing_plain.get(scope, set())
                if already_modern:
                    continue

            old = typed_name_info(token)
            if old:
                old_name, declaration, base, type_name, is_global = old
                if not is_global and scope == 0:
                    continue  # header variables such as ksmps are not names
                if base_is_reserved(base, reserved):
                    # `ksr` -> `sr:k` would shadow the sample rate.
                    continue
                key = (0 if is_global else scope, old_name)
                if key not in old_info:
                    old_info[key] = {
                        "old": old_name,
                        "base": base,
                        "type": type_name,
                        "is_global": is_global,
                        "scope": scope,
                        "first_index": index,
                        "merge": False,
                        "declaration": declaration,
                    }
                    old_order.append(key)
                if key not in first_keys:
                    first_keys.add(key)
                    first_decl.add((index, old_name))
                continue

            modern = modern_typed_info(token)
            if modern:
                base, type_name, is_global = modern
                modern_first.setdefault(
                    (0 if is_global else scope, base), index)
                if is_global:
                    global_types.setdefault(base, type_name)
                else:
                    existing_types.setdefault(scope, {}).setdefault(
                        base, type_name)
                continue

            plain = plain_base(token)
            if plain:
                base, is_global = plain
                if is_global:
                    global_plain.add(base)
                else:
                    existing_plain.setdefault(scope, set()).add(base)

    all_existing = set(global_plain) | set(global_types)
    for bases in existing_plain.values():
        all_existing |= bases
    for bases in existing_types.values():
        all_existing |= set(bases)

    # Globals first: their names are visible in every scope.
    used_global = set(reserved) | all_existing
    assigned_globals = set()
    for key in old_order:
        info = old_info[key]
        if not info["is_global"]:
            continue
        base = info["base"]
        modern_index = modern_first.get((0, base), 1 << 60)
        if base in global_types and global_types[base] == info["type"]:
            if modern_index < info["first_index"]:
                info["merge"] = True
                first_decl.discard((info["first_index"], info["old"]))
            # else: the old declaration comes first; keep it typed and let the
            # collapse pass strip the later modern declaration.
            new_base = base
        elif base in used_global or base in global_types:
            new_base = unique_base(base, used_global, reserved)
        else:
            new_base = base
        info["base"] = new_base
        used_global.add(new_base)
        assigned_globals.add(new_base)

    # Locals, per scope. A local may collide with a global, an existing
    # modern declaration, or another old name in the same scope.
    assigned_local = {}
    for key in old_order:
        info = old_info[key]
        if info["is_global"]:
            continue
        scope = info["scope"]
        etypes = existing_types.get(scope, {})
        used = (set(reserved) | assigned_globals | set(global_types)
                | global_plain | existing_plain.get(scope, set())
                | set(etypes) | assigned_local.get(scope, set()))
        base = info["base"]
        modern_index = modern_first.get((scope, base), 1 << 60)
        if base in etypes and etypes[base] == info["type"]:
            if modern_index < info["first_index"]:
                info["merge"] = True
                first_decl.discard((info["first_index"], info["old"]))
            new_base = base
        elif base in used or base in etypes:
            new_base = unique_base(base, used, reserved)
        else:
            new_base = base
        info["base"] = new_base
        assigned_local.setdefault(scope, set()).add(new_base)

    for info in old_info.values():
        info["declaration"] = "%s%s:%s" % (
            info["base"], "@global" if info["is_global"] else "",
            info["type"])

    globals_map = {}
    scopes = {}
    for key in old_order:
        info = old_info[key]
        if info["is_global"]:
            target = globals_map
        else:
            target = scopes.setdefault(info["scope"], {})
        target[info["old"]] = info
        if info["old"].endswith("[]"):
            target.setdefault(info["old"][:-2], info)

    for index, (record, scope) in enumerate(zip(records, ids)):
        if record.get("protected") or record["tag"] is not None \
                or not record["code"]:
            continue
        mapping = dict(globals_map)
        mapping.update(scopes.get(scope, {}))
        if not mapping:
            continue
        code = record["code"]
        masked, strings = mask_strings(code)
        for old in sorted(mapping, key=len, reverse=True):
            masked = re.sub(r"\b%s\b" % re.escape(old),
                            mapping[old]["base"], masked)

        names = declaration_names(record["code"])
        if any((index, token) in first_decl for token in names):
            patched = []
            types = []
            for token in names:
                info = mapping.get(token)
                if info:
                    if (index, token) in first_decl:
                        patched.append(info["declaration"])
                        types.append(info["type"])
                    else:
                        patched.append(info["base"])
                        types.append(None)
                else:
                    patched.append(token)
                    types.append(None)
            pos = masked.find("=")
            if pos > 0:
                masked = ", ".join(patched) + " " + masked[pos:].lstrip()
            else:
                if XIN_RE.match(record["code"]):
                    masked = ", ".join(patched) + " xin"
                else:
                    multi = MULTI_OUTPUT_CALL_RE.match(masked)
                    if multi:
                        masked = ", ".join(patched) + " " + \
                            masked[multi.end(1):].lstrip()
                    else:
                        parts = masked.split(None, 1)
                        if parts:
                            masked = ", ".join(patched) + (
                                " " + parts[1] if len(parts) > 1 else "")
            if "chnget(" in masked:
                type_name = next((item for item in types if item), None)
                if type_name:
                    scalar = type_name[:-2] if type_name.endswith("[]") \
                        else type_name
                    masked = re.sub(r"\bchnget\(", "chnget:%s(" % scalar,
                                    masked, count=1)
        record["code"] = unmask_strings(masked, strings)


def collapse_type_declarations(records):
    """Keep only the first typed declaration of each variable.

    Csound 7 declares a variable once per instrument/UDO; later assignments
    must use the bare base name. The first occurrence in code order wins, so
    an existing `foo:k` is kept and a later `foo:k` or converted `kFoo`
    becomes `foo`. Globals are declared once for the whole file.
    """
    ids = variable_scopes(records)
    declared = set()
    for index, record in enumerate(records):
        if record.get("protected") or record["tag"] is not None \
                or not record["code"]:
            continue
        names = declaration_names(record["code"])
        if not names:
            continue
        masked, strings = mask_strings(record["code"])
        # Only rewrite the declaration side, never a use on the right.
        xin = XIN_RE.match(record["code"])
        if xin:
            lhs_end = masked.rfind("xin")
        else:
            lhs_end = masked.find("=")
            if lhs_end < 0:
                # `arr:k[] init 3` declares through the first word.
                first_word = re.match(r"\s*\S+", masked)
                lhs_end = first_word.end() if first_word else -1
        if lhs_end <= 0:
            continue
        lhs = masked[:lhs_end]
        scope = ids[index]
        for token in names:
            info = modern_typed_info(token)
            if not info:
                continue
            base, _type, is_global = info
            key = (0 if is_global else scope, base)
            if key in declared:
                lhs = lhs.replace(token, base, 1)
            else:
                declared.add(key)
        if lhs != masked[:lhs_end]:
            masked = lhs + masked[lhs_end:]
            record["code"] = unmask_strings(masked, strings)


def reindent(records):
    """Rule 0: recompute indentation from block structure.

    Callers pass only <CsInstruments> body lines. The level changes solely
    on flow-control keywords (instr/opcode/if/then/else/elseif/endif/for/
    while/until/do/od/switch/endsw/endin/endop); every other line
    (rireturn, outs, ...) is rendered at the current level, except
    `<label>:` lines, which go to column 0 like instr/opcode. Statements
    extended over several lines with a trailing `\\` are protected by
    `parse_region` and are not reindented.
    """
    level = 0
    for record in records:
        if record["tag"] is not None or record.get("protected"):
            continue
        if not record["code"] and not record["comment"]:
            record["indent"] = ""
            continue
        words = code_words(record["code"]) if record["code"] else []
        first = words[0] if words else None
        label = None
        if record["code"]:
            match = LABEL_RE.match(record["code"])
            if match and match.group(1) not in SKIP_FIRST:
                # A `<label>:` line lives at column 0 like instr/opcode.
                # Only the statement after the colon (if any) can still
                # affect the level.
                label = match.group(1)
                words = code_words(record["code"][match.end():])
                first = words[0] if words else None
        if label is not None:
            render = 0
            nclose = sum(1 for word in words if word in CLOSERS)
            nopen = 0
            if "if" in words and "then" in words:
                nopen += 1
            for keyword in ("for", "while", "until"):
                if keyword in words and "do" in words:
                    nopen += 1
            if "switch" in words:
                nopen += 1
            level = max(0, level + nopen - nclose)
        elif first in TOP_OPEN:
            render = 0
            level = 1
        elif first in ("endin", "endop"):
            render = 0
            level = 0
        else:
            nclose = sum(1 for word in words if word in CLOSERS)
            nopen = 0
            if "if" in words and "then" in words:
                nopen += 1
            for keyword in ("for", "while", "until"):
                if keyword in words and "do" in words:
                    nopen += 1
            if "switch" in words:
                nopen += 1
            net = nopen - nclose
            if first in DEDENT_SELF:
                render = max(0, level - 1)
            else:
                render = max(0, level + min(0, net))
            level = max(0, level + net)
        record["indent"] = "  " * render

TAG_LINE_RE = re.compile(r"\s*<[^>]+>\s*$")


def split_comment(line):
    """Split line at the first `;` or `//` outside double quotes.

    Return (code, comment, marker) where comment is None when there is no
    comment. Block comments and multiline strings are handled by the
    caller's state.
    """
    in_string = False
    escaped = False
    for pos, char in enumerate(line):
        if in_string:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                in_string = False
            continue
        if char == '"':
            in_string = True
        elif char == ";":
            return line[:pos], line[pos + 1:], ";"
        elif char == "/" and pos + 1 < len(line) \
                and line[pos + 1] == "/":
            return line[:pos], line[pos + 2:], "//"
    return line, None, None


def scan_multiline(text, state):
    """Track `/* ... */` comments and `{{ ... }}` strings.

    Return (new_state, found). `found` is true when the line contains a
    marker, so the caller can leave the whole line untouched.
    """
    found = state is not None
    in_string = False
    escaped = False
    pos = 0
    while pos < len(text):
        if state == "comment":
            end = text.find("*/", pos)
            if end < 0:
                return "comment", True
            pos = end + 2
            state = None
            continue
        if state == "string":
            end = text.find("}}", pos)
            if end < 0:
                return "string", True
            pos = end + 2
            state = None
            continue

        char = text[pos]
        if in_string:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                in_string = False
            pos += 1
            continue
        if char == '"':
            in_string = True
            pos += 1
            continue
        if text.startswith("/*", pos):
            state = "comment"
            found = True
            pos += 2
            continue
        if text.startswith("{{", pos):
            state = "string"
            found = True
            pos += 2
            continue
        pos += 1
    return state, found


def sentence_case(text):
    """Lowercase all-caps comment, then capitalize each sentence start."""
    lowered = text.strip().lower()
    for acronym in ACRONYMS:
        lowered = re.sub(r"\b%s\b" % re.escape(acronym.lower()),
                         acronym, lowered)
    lowered = lowered.replace("n.b.", "N.B.")
    chars = list(lowered)
    for pos, char in enumerate(chars):
        if char.isalpha():
            chars[pos] = char.upper()
            break
    result = "".join(chars)
    for mark in (".", "!", "?"):
        result = re.sub(re.escape(mark) + r"\s+([a-z])",
                        lambda m: m.group(0)[:-1] + m.group(0)[-1].upper(),
                        result)
    return result


def is_mostly_upper(text):
    letters = [char for char in text if char.isalpha()]
    if not letters:
        return False
    upper = sum(1 for char in letters if char.isupper())
    # Deliberately below 1.0: shouting comments often embed lowercase
    # identifiers ('Live Input', gkmode, (ktrigger)) that pull the ratio
    # down; anything over 0.6 reads as all-caps.
    return upper / len(letters) > 0.6


def normalize_code_segment(segment):
    # Keep `=` inside command-line options such as --myoption=foo intact.
    # They are tokens starting with one or two dashes.
    option_marker = "\x01"
    segment = re.sub(
        r"(?<!\S)(--?[^\s]+)",
        lambda match: match.group(1).replace("=", option_marker),
        segment)

    segment = re.sub(r",\s*", ", ", segment)
    # Compound assignments are single operators: do not turn `+=` into `+ =`.
    segment = re.sub(
        r"\s*(<<=|>>=|\*\*=|&&=|\|\|=|\+=|-=|\*=|/=|%=|&=|\|=|\^=)\s*",
        r" \1 ",
        segment)
    segment = re.sub(r"\s*==\s*", " == ", segment)
    segment = re.sub(r"\s*!=\s*", " != ", segment)
    segment = re.sub(r"(?<![<>=!])\s*<=\s*", " <= ", segment)
    segment = re.sub(r"(?<![<>=!])\s*>=\s*", " >= ", segment)
    segment = re.sub(r"(?<![=!<>+\-*/%&|^~])\s*=\s*(?!=)",
                     " = ", segment)
    return re.sub(r" +", " ", segment).replace(
        option_marker, "=").strip()


def normalize_code(code):
    """Collapse whitespace runs outside string literals to one space.

    String literals are temporarily hidden behind placeholders so no rule can
    change their contents (including runs of spaces or punctuation).
    """
    strings = []

    def hide_string(match):
        strings.append(match.group(0))
        return "\x02%d\x03" % (len(strings) - 1)

    masked = STRING_SPLIT_RE.sub(hide_string, code)
    masked = normalize_code_segment(masked)
    masked = re.sub(r"\s+,", ",", masked)
    masked = re.sub(r"\(\s+", "(", masked)
    masked = re.sub(r"\s+\)", ")", masked)
    for index, string in enumerate(strings):
        masked = masked.replace("\x02%d\x03" % index, string)
    return masked.strip()


def tokens_outside_strings(code):
    chunks = STRING_SPLIT_RE.split(code)
    return " ".join(chunks[0::2]).split()


def wrap_comment(comment, indent, marker=";"):
    """Wrap comment into `indent + '<marker> ' + words` lines."""
    width = LINE_LIMIT - len(indent) - len(marker) - 1
    chunks = []
    current = ""
    for word in comment.split():
        if not current:
            current = word
        elif len(current) + 1 + len(word) <= width:
            current += " " + word
        else:
            chunks.append(current)
            current = word
    chunks.append(current)
    return [{"indent": indent, "code": "", "comment": chunk, "tag": None,
             "comment_marker": marker, "protected": False, "raw": None}
            for chunk in chunks]


def raw_record(line, raw_kind=None):
    """A record whose line is emitted back byte-for-byte.

    `raw_kind` marks the lines of a continued statement (a trailing `\\` or
    an implicit continuation after a comma or operator), so the new-syntax
    pass can find the whole block and rewrite its first and last line
    together.
    """
    return {"indent": "", "code": "", "comment": None, "tag": None,
            "comment_marker": None, "protected": True, "raw": line,
            "raw_kind": raw_kind}


# A line that ends with one of these tokens leaves the statement open, so
# Csound 7 reads the next line as part of it even without a backslash:
# `gi1 ftgen 0, 0, 8, -2, 0,` is continued by the next line. The classic `\\`
# marker is included.
CONTINUATION_END = set(",+-*/^<>&|([{\\")
# A `=` at the end of a line is not continued by Csound, and `?` is not an
# operator that can end a continued expression here.


def continues_statement(code):
    """True when `code` continues on the next line.

    This covers the explicit `\\` marker and the implicit continuation that
    Csound 7 accepts while a comma, operator or bracket leaves the statement
    incomplete.
    """
    text = code.rstrip()
    return bool(text) and text[-1] in CONTINUATION_END


def parse_region(lines):
    records = []
    multiline_state = None
    continuation = False
    for line in lines:
        if multiline_state is not None:
            records.append(raw_record(line))
            multiline_state, _ = scan_multiline(line, multiline_state)
            continue
        if continuation:
            # Further lines of a statement that is still open (a trailing
            # comma, operator, bracket or the classic `\\`).
            code, _comment, _marker = split_comment(line)
            next_state, _marker2 = scan_multiline(code, None)
            if next_state is not None:
                # The statement runs into a multiline comment or string; it
                # cannot be rewritten as one call.
                records.append(raw_record(line, "continuation-incomplete"))
                multiline_state = next_state
                continuation = False
            elif continues_statement(code):
                records.append(raw_record(line, "continuation"))
            else:
                records.append(raw_record(line, "continuation-end"))
                continuation = False
            continue
        if TAG_LINE_RE.match(line):
            records.append({"indent": "", "code": "", "comment": None,
                            "tag": line.rstrip(), "comment_marker": None,
                            "protected": False, "raw": None})
            continue
        indent = re.match(r"^[ \t]*", line).group(0).replace("\t", "  ")
        rest = line[len(re.match(r"^[ \t]*", line).group(0)):].replace(
            "\t", " ")
        code, comment, comment_marker = split_comment(rest)
        next_state, multiline_marker = scan_multiline(code, None)
        if multiline_marker or next_state is not None:
            records.append(raw_record(line))
            multiline_state = next_state
            continue
        if continues_statement(code):
            # A statement that continues on the next lines (e.g. a long
            # ftgen table). The whole block is kept together so the
            # new-syntax pass can rewrite its first and last line without
            # splitting it.
            records.append(raw_record(line, "continuation"))
            continuation = True
            continue
        comment = comment.strip() if comment is not None else None
        record = {"indent": indent, "code": normalize_code(code),
                  "comment": comment if comment else None, "tag": None,
                  "comment_marker": comment_marker if comment else None,
                  "protected": False, "raw": None}
        if record["comment"] and is_mostly_upper(record["comment"]):
            record["comment"] = sentence_case(record["comment"])
        records.append(record)
    return records


def split_code_comment(line):
    """Return (indent, code, comment, marker) for a raw physical line."""
    indent = re.match(r"^[ \t]*", line).group(0)
    code, comment, marker = split_comment(line[len(indent):])
    return indent, code, comment, marker


def convert_continued_calls(records, udo_arities, opcode_arities):
    """Rewrite single-output calls whose arguments span several lines.

    parse_region keeps each continued statement as a run of raw records, so
    the first and last physical line can be rewritten together: `var op
    args, \\` becomes `var = op(args, \\` and the closing `)` is appended to
    the last line. Everything between the two lines, including implicit or
    explicit continuation markers, stays byte-for-byte identical.
    """
    index = 0
    while index < len(records):
        kind = records[index].get("raw_kind") or ""
        if not kind.startswith("continuation"):
            index += 1
            continue
        end = index
        while end + 1 < len(records) \
                and (records[end + 1].get("raw_kind") or "").startswith(
                    "continuation"):
            end += 1
        block = records[index:end + 1]
        if block[-1].get("raw_kind") == "continuation-end" \
                and all(record.get("raw_kind") == "continuation"
                        for record in block[:-1]):
            convert_continued_block(block, udo_arities, opcode_arities)
        index = end + 1


def convert_continued_block(block, udo_arities, opcode_arities):
    """Convert one continued single-output call in place, or leave it."""
    pieces = []
    for record in block:
        _indent, code, _comment, _marker = split_code_comment(record["raw"])
        text = code.rstrip()
        if text.endswith("\\"):
            text = text[:-1].rstrip()
        pieces.append(text.strip())
    logical = " ".join(piece for piece in pieces if piece)
    # The arity and statement-form checks use the whole logical statement;
    # anything the single-line path would not convert stays untouched.
    converted = new_syntax_code(logical, udo_arities, opcode_arities)
    if converted is None or converted == logical:
        # Nothing to do, or the block is already in the converted form (a
        # later fixpoint pass must not wrap it again).
        return

    indent, code, comment, marker = split_code_comment(block[0]["raw"])
    stripped = code.rstrip()
    if not stripped:
        return
    if stripped.endswith("\\"):
        first_code = stripped[:-1].rstrip()
    else:
        first_code = stripped
    trailing = code[len(first_code):]  # `\\` and/or spaces before a comment

    # The single-line conversion decides the form: an assignment
    # (`var = op(args)`) or a statement call without outputs (`op(args)`).
    assignment = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*"
                          r"([A-Za-z_][A-Za-z0-9_]*)\(", converted)
    statement = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\(", converted)
    if assignment:
        var, op = assignment.group(1), assignment.group(2)
        match = CALL_RE.match(first_code)
        if not match:
            return
        prefix = "%s = %s(" % (var, op)
        args = first_code[match.end(2):].lstrip()
    elif statement:
        name = statement.group(1)
        if not first_code.startswith(name):
            return
        prefix = "%s(" % name
        args = first_code[len(name):].lstrip()
    else:
        return
    new_code = prefix + args + trailing
    if comment is not None:
        new_code += marker + comment
    block[0]["raw"] = indent + new_code

    indent, code, comment, marker = split_code_comment(block[-1]["raw"])
    trimmed = code.rstrip()
    tail = code[len(trimmed):]
    new_code = trimmed + ")" + tail
    if comment is not None:
        new_code += marker + comment
    block[-1]["raw"] = indent + new_code


def align_key(record):
    if record.get("protected") or record["tag"] is not None \
            or not record["code"]:
        return None
    words = tokens_outside_strings(record["code"])
    if len(words) < 2 or words[0] in SKIP_FIRST:
        return None
    return words[1]


KSAMPS_RE = re.compile(r"^ksmps\s*=")
SR_RE = re.compile(r"^sr\s*=")


def apply_ksmps(records, value):
    """Rule 7: set the header assignment to `ksmps = <value>`.

    Existing assignments are replaced wholesale; when none exists, one is
    inserted right after the `sr` line (or first in the body). Callers pass
    only <CsInstruments> body lines.
    """
    replaced = False
    found_sr = None
    for pos, record in enumerate(records):
        if record.get("protected") or record["tag"] is not None \
                or not record["code"]:
            continue
        if KSAMPS_RE.match(record["code"]):
            record["code"] = "ksmps = %d" % value
            replaced = True
        elif found_sr is None and SR_RE.match(record["code"]):
            found_sr = pos
    if replaced:
        return
    anchor = found_sr if found_sr is not None else -1
    indent = records[anchor]["indent"] if anchor >= 0 else ""
    records.insert(anchor + 1, {"indent": indent,
                                "code": "ksmps = %d" % value,
                                "comment": None, "tag": None,
                                "protected": False, "raw": None})


def align_variable_columns(records):
    """Rule 3: pad the variable column within same-opcode runs."""
    pos = 0
    while pos < len(records):
        key = align_key(records[pos])
        if key is None:
            pos += 1
            continue
        end = pos
        while (end + 1 < len(records)
               and align_key(records[end + 1]) == key):
            end += 1
        if end > pos:
            lengths = [len(tokens_outside_strings(records[m]["code"])[0])
                       for m in range(pos, end + 1)]
            width = max(lengths)
            # Assignment alignment is only a convenience: do not stretch it
            # over left-hand sides of very different lengths.
            if key != "=" or width - min(lengths) <= ASSIGN_ALIGN_MAX_GAP:
                for m in range(pos, end + 1):
                    first = tokens_outside_strings(records[m]["code"])[0]
                    rest = records[m]["code"][
                        records[m]["code"].find(first) + len(first):].lstrip()
                    records[m]["code"] = first.ljust(width) + " " + rest
        pos = end + 1


def align_trailing_comments(records):
    """Rule 5: align `;` within consecutive commented-code runs."""
    pos = 0
    while pos < len(records):
        if records[pos]["tag"] is None and records[pos]["code"] \
                and records[pos]["comment"]:
            end = pos
            while (end + 1 < len(records)
                   and records[end + 1]["tag"] is None
                   and records[end + 1]["code"]
                   and records[end + 1]["comment"]):
                end += 1
            if end > pos:
                column = max(len(records[m]["indent"] + records[m]["code"])
                             for m in range(pos, end + 1))
                for m in range(pos, end + 1):
                    missing = column - len(records[m]["indent"]
                                             + records[m]["code"])
                    records[m]["code"] += " " * missing
            pos = end + 1
        else:
            pos += 1


def rendered_length(record):
    # Measured with alignment padding intact: this is the length the line
    # will actually be rendered with, so alignment-induced overflow also
    # triggers rule 4 (the ~90 limit wins over alignment).
    marker = record.get("comment_marker") or ";"
    return len(record["indent"] + record["code"]
                + "  " + marker + " " + record["comment"])


def move_overlong_comments(records):
    """Rule 4 (+ standalone wrapping): move comments past the limit above.

    Return True when anything moved.
    """
    moved = False
    output = []
    for record in records:
        if record.get("protected") or record["tag"] is not None:
            output.append(record)
            continue
        if record["code"] and record["comment"] \
                and (len(record["comment"]) > COMMENT_MOVE_LIMIT
                     or rendered_length(record) > LINE_LIMIT):
            code = record["code"].rstrip()
            marker = record.get("comment_marker") or ";"
            output.extend(wrap_comment(record["comment"], record["indent"],
                                       marker))
            output.append({"indent": record["indent"], "code": code,
                           "comment": None, "tag": None,
                           "comment_marker": None, "protected": False,
                           "raw": None})
            moved = True
        elif not record["code"] and record["comment"] \
                and len(record["indent"]
                        + (record.get("comment_marker") or ";") + " "
                        + record["comment"]) > LINE_LIMIT:
            marker = record.get("comment_marker") or ";"
            output.extend(wrap_comment(record["comment"], record["indent"],
                                       marker))
            moved = True
        else:
            output.append(record)
    records[:] = output
    return moved


def build_line(record):
    if record.get("protected"):
        return record["raw"]
    if record["tag"] is not None:
        return record["tag"]
    marker = record.get("comment_marker") or ";"
    if record["code"] and record["comment"]:
        # NOTE: code is *not* rstripped here: align_trailing_comments
        # pads it with the spaces that put the comment in a shared column.
        return (record["indent"] + record["code"]
                + "  " + marker + " " + record["comment"]).rstrip()
    if record["code"]:
        return (record["indent"] + record["code"]).rstrip()
    if record["comment"]:
        return (record["indent"] + marker + " " + record["comment"]).rstrip()
    return ""


def fix_once(text, new_syntax=False, opcode_arities=None, ksmps=None,
             chnget=False, new_udos=False, vars=False):
    """A single modernization pass over the <CsInstruments> body.

    Everything outside <CsInstruments>...</CsInstruments> -- header prose,
    <CsOptions>, <CsScore>, all XML tags and the widget panels -- is left
    byte-for-byte identical.
    """
    lines = text.split("\n")
    start = next((pos for pos, line in enumerate(lines)
                  if line.strip() == "<CsInstruments>"), None)
    stop = next((pos for pos, line in enumerate(lines)
                 if line.strip() == "</CsInstruments>"), None)
    if start is None or stop is None or stop <= start:
        return text
    records = parse_region(lines[start + 1:stop])
    reindent(records)
    if ksmps is not None:
        apply_ksmps(records, ksmps)
    for record in records:
        if not record.get("protected") and record["tag"] is None \
                and record["code"]:
            converted = replace_outs_code(record["code"])
            if converted is not None:
                record["code"] = converted
    for record in records:
        if not record.get("protected") and record["tag"] is None \
                and record["code"]:
            converted = replace_legacy_calls(record["code"])
            if converted is not None:
                record["code"] = converted
    if chnget:
        for record in records:
            if not record.get("protected") and record["tag"] is None \
                    and record["code"]:
                converted = replace_chnget_code(record["code"], new_syntax)
                if converted is not None:
                    record["code"] = converted
    if new_syntax:
        udo_arities = collect_udo_arities(text)
        convert_continued_calls(records, udo_arities, opcode_arities)
        for record in records:
            if not record.get("protected") and record["tag"] is None \
                    and record["code"]:
                converted = new_syntax_code(record["code"], udo_arities,
                                            opcode_arities)
                if converted is not None:
                    record["code"] = converted
    if new_udos:
        for pos, record in enumerate(records):
            if record.get("protected") or record["tag"] is not None \
                    or not record["code"]:
                continue
            converted, xin_index = new_udo_code(records, pos)
            if converted is not None:
                record["code"] = converted
                if xin_index is not None:
                    xin_record = records[xin_index]
                    if xin_record.get("comment"):
                        # Keep a comment that was attached to the removed
                        # `xin` line instead of silently dropping it.
                        xin_record["code"] = ""
                    else:
                        xin_record["remove"] = True
        records[:] = [record for record in records
                      if not record.get("remove")]
    if vars:
        reserved = set(SKIP_FIRST)
        used = opcode_names_in_use(records)
        if opcode_arities is not None:
            reserved.update(used.intersection(opcode_arities))
        reserved.update(collect_udo_arities(text))
        reserved.update(RESERVED_VARIABLES)
        reserved.update(("out", "in", "xin", "xout", "return", "endin",
                         "endop", "prints", "init", "chnget", "chnset"))
        convert_variables(records, reserved)
        collapse_type_declarations(records)
    move_overlong_comments(records)
    align_variable_columns(records)
    for _ in range(10):
        for record in records:
            if record["tag"] is None and record["code"]:
                record["code"] = record["code"].rstrip()
        align_trailing_comments(records)
        if not move_overlong_comments(records):
            break
    for record in records:
        if record["tag"] is None and record["code"] \
                and not record["comment"]:
            record["code"] = record["code"].rstrip()
    new_body = [build_line(record) for record in records]
    return "\n".join(lines[:start + 1] + new_body + lines[stop:])


def fix_text(text, new_syntax=False, opcode_arities=None, ksmps=None,
             chnget=False, new_udos=False, vars=False):
    """Return the modernized file text (only the code region changes).

    Passes run until a fixpoint: moving a long comment above its line can
    split an alignment run, which changes padding on the next pass. Comment
    moves only ever go one way (trailing -> above), so this terminates.
    """
    for _ in range(10):
        fixed = fix_once(text, new_syntax=new_syntax,
                         opcode_arities=opcode_arities, ksmps=ksmps,
                         chnget=chnget, new_udos=new_udos, vars=vars)
        if fixed == text:
            return fixed
        text = fixed
    return text


def iter_csd_files(paths):
    for path in paths:
        if os.path.isfile(path):
            if path.endswith(".csd"):
                yield path
            continue
        for dirpath, _dirs, files in os.walk(path):
            for name in files:
                if name.endswith(".csd"):
                    yield os.path.join(dirpath, name)


def main():
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true",
                        help="report files needing changes, do not modify")
    parser.add_argument("--new-syntax", action="store_true",
                        help="also rewrite single-output calls "
                             "kval opcode ... as kval = opcode(...) and "
                             "statement calls without outputs as "
                             "opcode(...)")
    parser.add_argument("--chnget", action="store_true",
                        help="replace invalue/outvalue with chnget/chnset")
    parser.add_argument("--new-udos", action="store_true",
                        help="rewrite old UDO declarations in Csound 7 form")
    parser.add_argument("--vars", action="store_true",
                        help="rewrite prefix-typed variable names to Csound 7 "
                             "suffix types; implies --new-syntax and --chnget")
    parser.add_argument("--ksmps", type=int, default=None, metavar="N",
                        help="set `ksmps = N` in the orchestra header")
    parser.add_argument("paths", nargs="*", default=None,
                        help="files or directories to scan "
                             "(default: McCurdy Collection)")
    args = parser.parse_args()

    if args.ksmps is not None and args.ksmps <= 0:
        parser.error("--ksmps needs a positive integer")
    if args.vars:
        args.new_syntax = True
        args.chnget = True

    paths = args.paths if args.paths else DEFAULT_PATHS

    opcode_arities = None
    if args.new_syntax:
        try:
            opcode_arities = load_opcode_arities(OPCODES_XML)
            apply_no_output_arities(opcode_arities, load_no_output_opcodes())
        except (OSError, ET.ParseError) as exc:
            print("error: cannot load %s: %s" % (OPCODES_XML, exc),
                  file=sys.stderr)
            return 1

    scanned = 0
    changed = 0
    for path in sorted(iter_csd_files(paths)):
        with open(path, "r", encoding="utf-8") as handle:
            text = handle.read()
        scanned += 1
        fixed = fix_text(text, new_syntax=args.new_syntax,
                         opcode_arities=opcode_arities, ksmps=args.ksmps,
                         chnget=args.chnget, new_udos=args.new_udos,
                         vars=args.vars)
        if fixed == text:
            continue
        changed += 1
        relpath = os.path.relpath(path, REPO_ROOT)
        if args.check:
            print("NEEDS FIX %s" % relpath)
        else:
            with open(path, "w", encoding="utf-8") as handle:
                handle.write(fixed)
            print("fixed %s" % relpath)

    print("%s %d file(s), %d changed." %
          ("Checked" if args.check else "Processed", scanned, changed))
    return 0


if __name__ == "__main__":
    sys.exit(main())
