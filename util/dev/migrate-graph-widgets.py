#!/usr/bin/env python3

# Replace deprecated Graph widgets (BSBGraph) with their modern equivalents.
#
# A Graph widget could display three different things, selected at run time:
#
#   * a function table       -> BSBTableDisplay (Table Plot)
#   * a spectrum (dispfft)   -> BSBSpectrograph, fed with chnset
#   * an audio signal
#     (display opcode)       -> BSBScope, fed with chnset
#
# The script inspects the widget properties and the instrument code to decide
# which Graph widget shows what. Graph methods (findfft/findaudio/findtable)
# and the dispfft/display opcodes are rewritten accordingly. The widget's
# channel is reused where possible, so other messages addressed to it keep
# working. The file is edited as text, not parsed as XML, because orchestra
# code may contain characters that are invalid in XML.
#
# Dry run by default; pass --write to modify files.
#
# Usage:
#   python3 util/dev/migrate-graph-widgets.py [FILE|DIR ...]
#   python3 util/dev/migrate-graph-widgets.py --write [FILE|DIR ...]

import argparse
import os
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
DEFAULT_PATH = os.path.join(REPO_ROOT, "src", "Examples")

OBJECT_RE = re.compile(
    r'(?P<open><bsbObject\b[^>]*\btype="(?P<type>[^"]+)"[^>]*>)'
    r'(?P<body>.*?)(?P<close></bsbObject>)', re.S)
INSTRUMENT_SECTION_RE = re.compile(
    r"<CsInstruments\b[^>]*>(.*?)</CsInstruments\s*>",
    re.IGNORECASE | re.S)

GRAPH_SPECIFIC_TAGS = {
    "value", "objectName2", "zoomx", "zoomy", "dispx", "dispy",
    "modex", "modey", "showSelector", "showGrid", "showTableInfo",
    "showScrollbars", "enableTables", "enableDisplays", "all", "bgcolor",
}

COMMON_TAGS = [
    "objectName", "x", "y", "width", "height", "uuid", "widgetName",
    "visible", "enabled", "presetinclude", "midichan", "midicc",
    "description",
]

FFT_SIZES = (512, 1024, 2048, 4096, 8192)


@dataclass
class Call:
    name: str
    start: int
    end: int
    args: str
    args_start: int
    args_end: int
    style: str
    arg_spans: list[tuple[int, int]] = field(default_factory=list)


@dataclass
class DisplayEvent:
    kind: str  # "spectrum" or "scope"
    call: Call
    signal: str
    period: str | None = None
    size: str | None = None
    graph: int | None = None
    index: int = -1


@dataclass
class GraphInfo:
    index: int
    match: re.Match
    body: str
    fields: dict[str, str | None]
    indent: str
    child_indent: str
    methods: list[tuple[Call, str, str]] = field(default_factory=list)
    kind: str | None = None
    event: DisplayEvent | None = None
    caption: str | None = None
    channel: str | None = None


def sanitize_identifier(value: str) -> str:
    text = re.sub(r"[^A-Za-z0-9_]", "_", value.strip())
    text = re.sub(r"_+", "_", text).strip("_")
    if not text:
        return ""
    if text[0].isdigit():
        text = "sig_" + text
    return text


def tag_inner(body: str, tag: str) -> str | None:
    match = re.search(
        r"<%s\b[^>]*>(.*?)</%s>" % (re.escape(tag), re.escape(tag)),
        body, re.S)
    if match is not None:
        return match.group(1)
    if re.search(r"<%s\b[^>]*/>" % re.escape(tag), body):
        return ""
    return None


def tag_value(body: str, tag: str) -> str | None:
    inner = tag_inner(body, tag)
    return None if inner is None else inner.strip()


def parse_color(value: str | None) -> str | None:
    if value is None:
        return None
    match = re.search(r"#[0-9a-fA-F]{6,8}\b", value)
    if match is not None:
        return match.group(0).lower()
    rgb = {}
    for channel in ("r", "g", "b"):
        component = re.search(
            r"<%s>\s*(\d+)\s*</%s>" % (channel, channel), value)
        if component is None:
            return None
        rgb[channel] = max(0, min(255, int(component.group(1))))
    return "#{:02x}{:02x}{:02x}".format(rgb["r"], rgb["g"], rgb["b"])


def parse_string_literal(value: str | None) -> str | None:
    if value is None:
        return None
    text = value.strip()
    if len(text) >= 2 and text[0] in "\"'" and text[-1] == text[0]:
        inner = text[1:-1]
        return inner.replace("\\" + text[0], text[0]).replace("\\\\", "\\")
    return None


def number(value: str | None) -> float | None:
    if value is None:
        return None
    try:
        return float(value.strip())
    except ValueError:
        return None


def mask_code(text: str) -> str:
    """Return a copy of text with comments and string contents blanked out.

    Offsets and line breaks are preserved, and quote characters remain in
    place, so the masked text can be used to find calls and split arguments
    without being confused by text inside strings or comments.
    """
    out = list(text)
    n = len(text)
    i = 0
    while i < n:
        c = text[i]
        if c == ";" or (c == "/" and i + 1 < n and text[i + 1] == "/"):
            while i < n and text[i] not in "\r\n":
                out[i] = " "
                i += 1
            continue
        if c == "/" and i + 1 < n and text[i + 1] == "*":
            out[i] = out[i + 1] = " "
            i += 2
            while i < n:
                if text[i] == "*" and i + 1 < n and text[i + 1] == "/":
                    out[i] = out[i + 1] = " "
                    i += 2
                    break
                if text[i] not in "\r\n":
                    out[i] = " "
                i += 1
            continue
        if c in "\"'":
            quote = c
            out[i] = c
            i += 1
            while i < n:
                ch = text[i]
                if ch == "\\":
                    out[i] = " "
                    if i + 1 < n and text[i + 1] not in "\r\n":
                        out[i + 1] = " "
                    i += 2
                    continue
                if ch == quote:
                    out[i] = quote
                    i += 1
                    break
                if ch not in "\r\n":
                    out[i] = " "
                i += 1
            continue
        i += 1
    return "".join(out)


def split_call_args(original: str, masked: str, base: int) -> list[tuple[int, int]]:
    """Return absolute (start, end) spans of top-level comma-separated args."""
    spans = []
    depth = 0
    start = 0
    for i, c in enumerate(masked):
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth = max(0, depth - 1)
        elif c == "," and depth == 0:
            spans.append((base + start, base + i))
            start = i + 1
    if masked.strip() or spans:
        spans.append((base + start, base + len(masked)))
    return spans


def iter_calls(text: str, masked: str, names: set[str],
               offset: int = 0) -> list[Call]:
    calls = []
    n = len(masked)
    i = 0
    while i < n:
        c = masked[i]
        if c.isalpha() or c == "_":
            j = i + 1
            while j < n and (masked[j].isalnum() or masked[j] == "_"):
                j += 1
            word = masked[i:j]
            if word in names:
                k = j
                while k < n and masked[k] in " \t":
                    k += 1
                if k < n and masked[k] == "(":
                    depth = 0
                    p = k
                    while p < n:
                        if masked[p] == "(":
                            depth += 1
                        elif masked[p] == ")":
                            depth -= 1
                            if depth == 0:
                                break
                        p += 1
                    if p < n and depth == 0:
                        call = Call(
                            name=word,
                            start=offset + i,
                            end=offset + p + 1,
                            args=text[k + 1:p],
                            args_start=offset + k + 1,
                            args_end=offset + p,
                            style="paren",
                        )
                        arg_spans = split_call_args(
                            text[k + 1:p], masked[k + 1:p], offset + k + 1)
                        call.arg_spans = arg_spans
                        calls.append(call)
                        i = p + 1
                        continue
                else:
                    p = k
                    while p < n and masked[p] not in "\r\n":
                        p += 1
                    end = p
                    while end > k and masked[end - 1] in " \t":
                        end -= 1
                    call = Call(
                        name=word,
                        start=offset + i,
                        end=offset + end,
                        args=text[k:end],
                        args_start=offset + k,
                        args_end=offset + end,
                        style="command",
                    )
                    call.arg_spans = split_call_args(
                        text[k:end], masked[k:end], offset + k)
                    calls.append(call)
                    i = end
                    continue
            i = j
            continue
        i += 1
    return calls


def call_arg(text: str, call: Call, index: int) -> str | None:
    if index >= len(call.arg_spans):
        return None
    start, end = call.arg_spans[index]
    return text[start:end].strip()


def arg_span(call: Call, index: int) -> tuple[int, int] | None:
    if index >= len(call.arg_spans):
        return None
    return call.arg_spans[index]


def newline_for(text: str) -> str:
    return "\r\n" if "\r\n" in text else "\n"


def render_tag(name: str, inner: str | None, child_indent: str,
               newline: str) -> str:
    if inner is None:
        return ""
    if inner == "":
        return f"{child_indent}<{name}/>{newline}"
    return f"{child_indent}<{name}>{inner}</{name}>{newline}"


def parse_block_fields(body: str) -> dict[str, str | None]:
    fields = {}
    for tag in COMMON_TAGS + list(GRAPH_SPECIFIC_TAGS):
        fields[tag] = tag_inner(body, tag)
    return fields


def collect_channels(text: str) -> tuple[list[re.Match], set[str]]:
    graphs = []
    used = set()
    for match in OBJECT_RE.finditer(text):
        body = match.group("body")
        if match.group("type") == "BSBGraph":
            graphs.append(match)
        else:
            for tag in ("objectName", "objectName2", "widgetName"):
                value = tag_value(body, tag)
                if value:
                    used.add(value)
    return graphs, used


def display_value(raw: str | None, default: str) -> str:
    if raw is None:
        return default
    return raw.strip() or default


def canonical_fft_size(value: float | None) -> int:
    if value is None or value <= 0:
        return 2048
    return min(FFT_SIZES, key=lambda size: (abs(size - value), size))


def update_freq_from_period(period: str | None) -> int:
    value = number(period)
    if value is None or value <= 0.0:
        return 20
    return max(1, min(30, int(round(1.0 / value))))


def make_replacement(graph: GraphInfo, channel: str, newline: str) -> tuple[str, list[str]]:
    fields = graph.fields
    kind = graph.kind
    body_lines = []
    type_name = {
        "table": "BSBTableDisplay",
        "spectrograph": "BSBSpectrograph",
        "scope": "BSBScope",
    }[kind]
    open_tag = re.sub(
        r'(\btype=")[^"]+(")',
        lambda m: m.group(1) + type_name + m.group(2),
        graph.match.group("open"), count=1)

    def common(tag: str, default: str | None = None, override: str | None = None) -> None:
        if override is not None:
            inner = override
        elif fields.get(tag) is not None:
            inner = fields[tag]
        elif default is not None:
            inner = default
        else:
            return
        line = render_tag(tag, inner, graph.child_indent, newline)
        if line:
            body_lines.append(line)

    common("objectName", override=channel if kind != "scope" else "")
    for tag in ("x", "y", "width", "height", "uuid"):
        common(tag, "0")
    common("widgetName", "")
    common("visible", "true")
    common("enabled", "true")
    if fields.get("presetinclude") is not None:
        common("presetinclude", "true")
    common("midichan", "0")
    common("midicc", "-3")
    common("description", "")

    bg = parse_color(fields.get("bgcolor"))
    changes = []

    if kind == "table":
        foreground = "#ffc103"
        background = bg or "#181818"
        zoom = number(fields.get("zoomx"))
        if zoom is None or zoom <= 0.0:
            zoom = 1.0
        show_grid = fields.get("showGrid")
        specific = [
            ("foreground", foreground),
            ("background", background),
            ("gridcolor", "#48a0a0a0"),
        ]
        if show_grid is not None:
            specific.append(("showGrid", show_grid.strip() or "true"))
        specific += [
            ("samplerate", "1"),
            ("range", "0.00"),
            ("linewidth", "1"),
            ("plottype", "line"),
            ("pointradius", "0"),
            ("zoom", f"{zoom:.6f}"),
        ]
        # Make sure the widget has a channel even when the old graph relied on
        # its menu; otherwise it cannot be told which table to show.
        if fields.get("objectName2") is not None:
            pass  # handled by channel selection
    elif kind == "spectrograph":
        event = graph.event
        fft_size = canonical_fft_size(number(event.size) if event else None)
        update_freq = update_freq_from_period(event.period if event else None)
        peak_channel = ""
        for call, method, value in graph.methods:
            if method == "peakchannel":
                literal = parse_string_literal(value)
                if literal is not None:
                    peak_channel = literal
        specific = [
            ("fftsize", str(fft_size)),
            ("updatefreq", str(update_freq)),
            ("windowtype", "hann"),
            ("beta", "8.6"),
            ("minfreq", "0"),
            ("maxfreq", "0"),
            ("minamp", "-90"),
            ("maxamp", "0"),
            ("rendermode", "fill"),
            ("source", "audio"),
            ("userealfreqs", "true"),
            ("decimate", "true"),
            ("pointsize", "3"),
            ("pointopacity", "0.95"),
            ("gausswidth", "25"),
            ("gausspower", "false"),
            ("peakchannel", peak_channel),
            ("bgcolor", bg or "#101010"),
            ("foreground", "#40ff40"),
            ("gridcolor", "#ffff7f"),
        ]
    else:  # scope
        zoomx = number(fields.get("zoomx"))
        zoomy = number(fields.get("zoomy"))
        if zoomx is None or zoomx <= 0.0:
            zoomx = 1.0
        if zoomy is None or zoomy <= 0.0:
            zoomy = 1.0
        specific = [
            ("objectName2", channel),
            ("value", "0.00000000"),
            ("type", "scope"),
            ("source", "named"),
            ("zoomx", f"{zoomx:.8f}"),
            ("zoomy", f"{zoomy:.8f}"),
            ("dispx", display_value(fields.get("dispx"), "1.00000000")),
            ("dispy", display_value(fields.get("dispy"), "1.00000000")),
            ("mode", "0.00000000"),
            ("triggermode", "NoTrigger"),
            ("antialias", "true"),
            ("bgcolor", bg or "#161616"),
            ("foreground", "#40ff40"),
            ("gridcolor", "#c4c4c4"),
            ("showoverlay", "true"),
            ("showruler", "false"),
        ]

    for tag, value in specific:
        body_lines.append(render_tag(tag, value, graph.child_indent, newline))

    # Scope has both objectName (empty) and objectName2; insert objectName2
    # after the common identity fields is fine for the XML loader.
    text = (
        open_tag + newline
        + "".join(body_lines)
        + graph.indent + graph.match.group("close")
    )
    return text, changes


def line_bounds(text: str, start: int, end: int) -> tuple[int, int, bool]:
    line_start = text.rfind("\n", 0, start) + 1
    if line_start > 0 and text[line_start - 1:line_start] == "\r":
        line_start -= 1
    line_end = text.find("\n", end)
    if line_end < 0:
        line_end = len(text)
    else:
        line_end += 1
    before = text[line_start:start].strip()
    after = text[end:line_end].strip()
    return line_start, line_end, not before and not after


def quote_literal(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def migrate_text(text: str) -> tuple[str, list[str]]:
    newline = newline_for(text)
    changes: list[str] = []
    edits: list[tuple[int, int, str]] = []
    edit_keys: set[tuple[int, int]] = set()

    def add_edit(start: int, end: int, replacement: str, description: str) -> None:
        if (start, end) in edit_keys:
            return
        edit_keys.add((start, end))
        edits.append((start, end, replacement))
        changes.append(description)

    graph_matches, used_channels = collect_channels(text)
    if not graph_matches:
        return text, changes

    graphs: list[GraphInfo] = []
    channel_to_graph: dict[str, int] = {}
    for index, match in enumerate(graph_matches):
        body = match.group("body")
        line_start = text.rfind("\n", 0, match.start()) + 1
        indent = text[line_start:match.start()]
        if indent.strip():
            indent = ""
        child_match = re.search(r"\n([ \t]+)<", body)
        child_indent = child_match.group(1) if child_match else (indent + " ")
        graph = GraphInfo(
            index=index,
            match=match,
            body=body,
            fields=parse_block_fields(body),
            indent=indent,
            child_indent=child_indent,
        )
        graphs.append(graph)
        for tag in ("objectName", "objectName2", "widgetName"):
            value = tag_value(body, tag)
            if value and value not in channel_to_graph:
                channel_to_graph[value] = index

    # Gather calls from the orchestra (and any CsInstruments sections).
    all_calls: list[Call] = []
    for section in INSTRUMENT_SECTION_RE.finditer(text):
        section_text = section.group(1)
        base = section.start(1)
        masked = mask_code(section_text)
        all_calls.extend(iter_calls(
            section_text, masked,
            {"dispfft", "display", "outvalue", "outvaluek",
             "chnset", "chnsetk"},
            base))

    events: list[DisplayEvent] = []
    property_calls: list[tuple[Call, int, str, str]] = []
    plain_writes: list[tuple[Call, int]] = []
    for call in all_calls:
        if call.name in ("dispfft", "display"):
            signal = call_arg(text, call, 0)
            if signal is None:
                continue
            event = DisplayEvent(
                kind="spectrum" if call.name == "dispfft" else "scope",
                call=call,
                index=len(events),
                signal=signal,
                period=call_arg(text, call, 1),
                size=call_arg(text, call, 2) if call.name == "dispfft" else None,
            )
            events.append(event)
        elif call.name in ("outvalue", "outvaluek"):
            first = call_arg(text, call, 0)
            channel = parse_string_literal(first)
            if channel is None:
                continue
            second = call_arg(text, call, 1)
            if second is None:
                continue
            if "/" in channel:
                base, method = channel.split("/", 1)
                graph_index = channel_to_graph.get(base)
                if graph_index is not None:
                    property_calls.append((call, graph_index, method, second))
            else:
                graph_index = channel_to_graph.get(channel)
                if graph_index is not None:
                    plain_writes.append((call, graph_index))
        elif call.name in ("chnset", "chnsetk"):
            value_arg = call_arg(text, call, 0)
            channel_arg = call_arg(text, call, 1)
            channel = parse_string_literal(channel_arg)
            if value_arg is not None and channel is not None:
                graph_index = channel_to_graph.get(channel)
                if graph_index is not None:
                    plain_writes.append((call, graph_index))

    # Attach graph methods.
    for call, graph_index, method, value in property_calls:
        graphs[graph_index].methods.append((call, method, value))

    def event_caption_matches(event: DisplayEvent, caption: str) -> bool:
        return caption in event.signal or event.signal in caption

    assigned_events: set[int] = set()

    def assign_event(graph: GraphInfo, kind: str,
                     caption: str | None) -> None:
        candidates = [
            (i, e) for i, e in enumerate(events)
            if i not in assigned_events and e.kind == kind]
        chosen = None
        if caption is not None:
            for i, event in candidates:
                if event_caption_matches(event, caption):
                    chosen = (i, event)
                    break
        if chosen is None and len(candidates) == 1:
            chosen = candidates[0]
        if chosen is not None:
            index, event = chosen
            assigned_events.add(index)
            graph.event = event
            event.graph = graph.index

    # 1. Explicit graph methods decide the kind unambiguously.
    for graph in graphs:
        method_names = [method for _, method, _ in graph.methods]
        if "findfft" in method_names:
            graph.kind = "spectrograph"
            for _, method, value in graph.methods:
                if method == "findfft":
                    graph.caption = parse_string_literal(value)
                    break
        elif "findaudio" in method_names:
            graph.kind = "scope"
            for _, method, value in graph.methods:
                if method == "findaudio":
                    graph.caption = parse_string_literal(value)
                    break
        elif "findtable" in method_names:
            graph.kind = "table"

    for graph in graphs:
        if graph.kind == "spectrograph":
            assign_event(graph, "spectrum", graph.caption)
        elif graph.kind == "scope":
            assign_event(graph, "scope", graph.caption)

    # 2. Match remaining display opcodes to graphs without explicit methods.
    unclassified = [g for g in graphs if g.kind is None]
    unassigned = [e for e in events if e.index not in assigned_events]

    def has_strong_table_evidence(graph: GraphInfo) -> bool:
        if tag_value(graph.body, "objectName2"):
            return True
        if tag_value(graph.body, "enableTables") == "false":
            return False
        if tag_value(graph.body, "enableDisplays") == "false":
            return True
        return False

    # A single remaining display and a single graph that can display it.
    if len(unclassified) == 1 and len(unassigned) == 1:
        graph = unclassified[0]
        event = unassigned[0]
        if (tag_value(graph.body, "enableDisplays") != "false"
                and not has_strong_table_evidence(graph)):
            graph.kind = ("spectrograph" if event.kind == "spectrum"
                          else "scope")
            graph.event = event
            event.graph = graph.index
            assigned_events.add(event.index)
            unclassified = []
            unassigned = []
        elif tag_value(graph.body, "enableTables") == "false":
            graph.kind = ("spectrograph" if event.kind == "spectrum"
                          else "scope")
            graph.event = event
            event.graph = graph.index
            assigned_events.add(event.index)
            unclassified = []
            unassigned = []

    # Same count of remaining graphs and display calls, none clearly a table.
    if (unclassified and len(unclassified) == len(unassigned)
            and all(tag_value(g.body, "enableDisplays") != "false"
                    and not has_strong_table_evidence(g)
                    for g in unclassified)):
        for graph, event in zip(unclassified, unassigned):
            graph.kind = ("spectrograph" if event.kind == "spectrum"
                          else "scope")
            graph.event = event
            event.graph = graph.index
            assigned_events.add(event.index)
        unclassified = []
        unassigned = []

    # A graph with tables disabled and displays enabled must be a display.
    for graph in list(unclassified):
        if (tag_value(graph.body, "enableTables") == "false"
                and tag_value(graph.body, "enableDisplays") != "false"):
            candidates = [e for e in events
                          if e.index not in assigned_events]
            if candidates:
                event = candidates[0]
                graph.kind = ("spectrograph" if event.kind == "spectrum"
                              else "scope")
                graph.event = event
                event.graph = graph.index
                assigned_events.add(event.index)
                unclassified.remove(graph)

    # Everything else is a table graph.
    for graph in graphs:
        if graph.kind is None:
            graph.kind = "table"

    # Assign unique channels for the replacement widgets.
    chosen_channels: set[str] = set(used_channels)

    def unique_channel(base: str, index: int) -> str:
        candidate = base or ("graph%d" % (index + 1))
        if candidate not in chosen_channels:
            chosen_channels.add(candidate)
            return candidate
        suffix = 2
        while "%s_%d" % (candidate, suffix) in chosen_channels:
            suffix += 1
        result = "%s_%d" % (candidate, suffix)
        chosen_channels.add(result)
        return result

    for graph in graphs:
        body = graph.body
        obj_name = tag_value(body, "objectName") or ""
        obj_name2 = tag_value(body, "objectName2") or ""
        if graph.kind == "table":
            base = obj_name2 or obj_name
            if not base:
                # No channel was ever used to select a table. Give the new
                # widget a usable channel and mention it in the report.
                base = graph.fields.get("widgetName") or ""
        elif graph.kind == "spectrograph":
            base = obj_name
            if not base and graph.event is not None:
                base = sanitize_identifier(graph.event.signal)
            if not base and graph.caption:
                base = sanitize_identifier(graph.caption)
        else:
            base = obj_name
            if not base and graph.event is not None:
                base = sanitize_identifier(graph.event.signal)
        graph.channel = unique_channel(sanitize_identifier(base), graph.index)
        if not (obj_name or obj_name2) and graph.kind == "table":
            changes.append(
                "warning: graph had no channel; assigned channel %s "
                "(send the table number to it)" % graph.channel)

    # Replace widget XML.
    for graph in graphs:
        replacement, widget_changes = make_replacement(
            graph, graph.channel, newline)
        add_edit(
            graph.match.start(), graph.match.end(), replacement,
            "graph %s -> %s (channel %s)" % (
                graph.fields.get("objectName") or
                graph.fields.get("objectName2") or
                ("#%d" % (graph.index + 1)),
                {"table": "TablePlot", "spectrograph": "Spectrograph",
                 "scope": "Scope"}[graph.kind],
                graph.channel))
        changes.extend(widget_changes)

    # Map old graph channels to the new channel used by the widget.
    old_to_new: dict[str, str] = {}
    for graph in graphs:
        for tag in ("objectName", "objectName2", "widgetName"):
            value = tag_value(graph.body, tag)
            if value:
                old_to_new[value] = graph.channel

    # Replace display opcodes with chnset for matched graphs.
    replaced_events: set[int] = set()
    for graph in graphs:
        if graph.kind not in ("spectrograph", "scope") or graph.event is None:
            continue
        event = graph.event
        event_index = event.index
        if event_index in replaced_events:
            continue
        replaced_events.add(event_index)
        call = event.call
        replacement = (
            'chnset(%s, %s)' % (event.signal, quote_literal(graph.channel))
            if call.style == "paren"
            else 'chnset %s, %s' % (event.signal, quote_literal(graph.channel))
        )
        add_edit(
            call.start, call.end, replacement,
            "%s %s -> chnset %s, %s" % (
                call.name, event.signal, event.signal, quote_literal(graph.channel)))

    # Handle graph methods and channel writes.
    for call, graph_index, method, value in property_calls:
        graph = graphs[graph_index]
        if method in ("findfft", "findaudio"):
            if graph.kind not in ("spectrograph", "scope"):
                # Also remove these from table graphs: the methods no longer
                # exist on the replacement.
                pass
            line_start, line_end, standalone = line_bounds(
                text, call.start, call.end)
            if standalone:
                add_edit(line_start, line_end, "",
                         "removed graph method %s/%s" % (
                             tag_value(graph.body, "objectName") or
                             tag_value(graph.body, "objectName2") or "",
                             method))
            else:
                add_edit(call.start, call.end, "",
                         "removed graph method %s/%s" % (
                             tag_value(graph.body, "objectName") or
                             tag_value(graph.body, "objectName2") or "",
                             method))
        elif method == "findtable":
            if graph.kind == "table":
                second = call_arg(text, call, 1)
                if second is not None:
                    replacement = (
                        'chnset(%s, %s)' % (second, quote_literal(graph.channel))
                        if call.style == "paren"
                        else 'chnset %s, %s' % (second, quote_literal(graph.channel))
                    )
                    add_edit(call.start, call.end, replacement,
                             "graph findtable -> chnset %s, %s" % (
                                 second, quote_literal(graph.channel)))
            else:
                line_start, line_end, standalone = line_bounds(
                    text, call.start, call.end)
                if standalone:
                    add_edit(line_start, line_end, "",
                             "removed graph method /findtable")
                else:
                    add_edit(call.start, call.end, "",
                             "removed graph method /findtable")
        elif method == "peakchannel":
            if graph.kind == "spectrograph":
                first = call_arg(text, call, 0)
                if first is not None:
                    new_first = quote_literal(graph.channel + "/peakchannel")
                    span = arg_span(call, 0)
                    if span is not None and new_first != first.strip():
                        add_edit(span[0], span[1], new_first,
                                 "rewrote graph peakchannel to %s/peakchannel"
                                 % graph.channel)
            else:
                line_start, line_end, standalone = line_bounds(
                    text, call.start, call.end)
                if standalone:
                    add_edit(line_start, line_end, "",
                             "removed unsupported graph method %s/peakchannel"
                             % (tag_value(graph.body, "objectName") or ""))
                else:
                    add_edit(call.start, call.end, "",
                             "removed unsupported graph method /peakchannel")
        elif method == "freeze":
            # The replacement widgets have no freeze method.
            line_start, line_end, standalone = line_bounds(
                text, call.start, call.end)
            if standalone:
                add_edit(line_start, line_end, "",
                         "removed unsupported graph method /freeze")
            else:
                add_edit(call.start, call.end, "",
                         "removed unsupported graph method /freeze")
        else:
            # Generic property messages: rewrite the channel prefix when the
            # replacement channel differs.
            first = call_arg(text, call, 0)
            if parse_string_literal(first) is not None:
                new_first = quote_literal(graph.channel + "/" + method)
                span = arg_span(call, 0)
                if span is not None and new_first != first.strip():
                    add_edit(span[0], span[1], new_first,
                             "rewrote graph property %s/%s to %s/%s" % (
                                 parse_string_literal(first).split("/", 1)[0],
                                 method, graph.channel, method))

    # Table graphs: the old Graph interpreted negative values as table
    # numbers. TablePlot expects the (positive) table number directly.
    for call, graph_index in plain_writes:
        graph = graphs[graph_index]
        if graph.kind != "table":
            continue
        old_channels = {
            tag_value(graph.body, tag)
            for tag in ("objectName", "objectName2")
            if tag_value(graph.body, tag)
        }
        if call.name in ("outvalue", "outvaluek"):
            channel = parse_string_literal(call_arg(text, call, 0))
            value_index = 1
        else:
            channel = parse_string_literal(call_arg(text, call, 1))
            value_index = 0
        if channel is None or channel not in old_channels:
            continue
        value_arg = call_arg(text, call, value_index)
        if value_arg is None:
            continue
        stripped = value_arg.lstrip()
        if stripped.startswith("-") and not stripped.startswith("--"):
            new_arg = stripped[1:].lstrip()
            if not new_arg:
                continue
            span = arg_span(call, value_index)
            if span is not None:
                add_edit(span[0], span[1], new_arg,
                         "table graph %s: negative table number -> positive"
                         % channel)

    # Report unmatched display opcodes as warnings without touching them.
    for event in events:
        if event.index not in assigned_events and event.graph is None:
            changes.append(
                "warning: %s %s was not matched to a graph and was left "
                "unchanged" % (event.call.name, event.signal))

    # Apply edits from the end so offsets stay valid.
    result = text
    for start, end, replacement in sorted(
            edits, key=lambda item: (item[0], item[1]), reverse=True):
        result = result[:start] + replacement + result[end:]
    return result, changes


def resolve_cli_paths(raw_paths):
    """Resolve paths, tolerating unquoted paths that contain spaces.

    If an argument does not exist, try joining it with following arguments
    with single spaces until an existing path is found. This lets
    ``dir with spaces/file.csd`` work even when the shell split it.
    """
    resolved = []
    index = 0
    while index < len(raw_paths):
        raw = raw_paths[index]
        if os.path.exists(raw):
            resolved.append(raw)
            index += 1
            continue
        found = None
        for end in range(index + 1, len(raw_paths) + 1):
            candidate = " ".join(raw_paths[index:end])
            if os.path.exists(candidate):
                found = candidate
                index = end
                break
        if found is not None:
            resolved.append(found)
        else:
            resolved.append(raw)
            index += 1
    return resolved


def iter_csd_files(paths):
    for path in paths:
        if os.path.isdir(path):
            for dirpath, _dirnames, filenames in os.walk(path):
                for name in sorted(filenames):
                    if name.lower().endswith(".csd"):
                        yield os.path.join(dirpath, name)
        elif os.path.isfile(path):
            yield path


def display_path(path):
    absolute = os.path.abspath(path)
    if absolute.startswith(REPO_ROOT + os.sep):
        return os.path.relpath(absolute, REPO_ROOT)
    return path


def main():
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true",
                        help="modify the files (default: dry run)")
    parser.add_argument("--check", action="store_true",
                        help="report only, do not modify (the default)")
    parser.add_argument("paths", nargs="*", default=None,
                        help="files or directories to scan "
                             "(default: src/Examples)")
    args = parser.parse_args()

    if args.write and args.check:
        parser.error("--write and --check are mutually exclusive")

    paths = resolve_cli_paths(args.paths) if args.paths else [DEFAULT_PATH]
    missing = [path for path in paths if not os.path.exists(path)]
    for path in missing:
        print("error: no such file or directory: %s" % path, file=sys.stderr)
    scanned = 0
    migrated = 0
    change_count = 0
    skipped = 0

    for path in sorted(iter_csd_files(paths)):
        try:
            with open(path, "r", encoding="utf-8", newline="") as handle:
                text = handle.read()
        except (OSError, UnicodeDecodeError) as error:
            print("skip %s: %s" % (path, error), file=sys.stderr)
            skipped += 1
            continue

        scanned += 1
        migrated_text, changes = migrate_text(text)
        if migrated_text == text and not changes:
            continue
        if migrated_text != text:
            migrated += 1
            print("%s %s" % ("migrated" if args.write else "would migrate",
                             display_path(path)))
            for change in changes:
                print("  " + change)
            change_count += len(changes)
            if args.write:
                with open(path, "w", encoding="utf-8", newline="") as handle:
                    handle.write(migrated_text)
        else:
            # Only warnings, no edits.
            print("%s %s (no changes)" % (
                "checked" if args.check else "no changes", display_path(path)))
            for change in changes:
                print("  " + change)

    verb = "Migrated" if args.write else "Would migrate"
    print("%s %d file(s), %d change(s); scanned %d, skipped %d." %
          (verb, migrated, change_count, scanned, skipped))
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
