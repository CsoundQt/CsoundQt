#!/usr/bin/env python3

# One-time migration of widget panels to logical points.
#
# CsoundQt 7.5 stores widget geometry, fonts and visual dimensions in
# csoundqt points ("pt"). At the default widget scale (100 %) one point is one
# logical pixel, so every legacy pixel number carries over unchanged. Panels
# are marked with <bsbPanel units="pt">; a file without the marker is read as
# a legacy pixel panel and is saved in the new form on the next save.
#
# Two things are needed to migrate a file ahead of time:
#
#   1. Add units="pt" to the <bsbPanel> start tag.
#   2. Buttons and drop-downs were the only widgets that stored their font
#      size in Qt typographic points. Multiply just their <fontsize> by 4/3,
#      which keeps the rendered text identical at 100 %.
#
# All other values (geometry, borders, paddings, other fonts, values) are
# already panel points and stay unchanged. Panels that are already migrated
# are skipped, so the script is idempotent.
#
# Only the widget panel section is touched. The Csound code and all other
# sections stay byte-for-byte identical, including the line endings.
#
# Usage:
#   python3 util/dev/migrate-widget-panels.py [FILE|DIR ...]
#   python3 util/dev/migrate-widget-panels.py --write [FILE|DIR ...]
#
# The default is a dry run that only reports what would change. Pass --write
# to modify the files. Without arguments the bundled CsoundQt examples are
# scanned; pass other directories (e.g. src/Examples) to cover them too.

import argparse
import os
import re
import sys

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
DEFAULT_PATH = os.path.join(REPO_ROOT, "src", "Examples", "CsoundQt")

PANEL_OPEN_RE = re.compile(r"<bsbPanel\b[^>]*>")
PANEL_CLOSE = "</bsbPanel>"
OBJECT_RE = re.compile(
    r'(?P<open><bsbObject\b[^>]*\btype="(?P<type>[A-Za-z0-9_]+)"[^>]*>)'
    r"(?P<body>.*?)(?P<close></bsbObject>)",
    re.S)
FONTSIZE_RE = re.compile(r"<fontsize>(?P<value>[^<]*)</fontsize>")
UNIT_ATTR_RE = re.compile(r"\bunits\s*=")
LEGACY_POINT_FONTS = {"BSBButton", "BSBDropdown"}


def format_points(value):
    """Compact decimal form, matching the widget XML writer."""
    text = f"{value:.4f}".rstrip("0").rstrip(".")
    return text if text not in ("", "-0") else "0"


def migrate_text(text):
    """Return (migrated_text, changes).

    changes is a list of human-readable strings describing what was changed.
    An empty list means the text needs no migration.
    """
    changes = []

    def convert_object(match):
        if match.group("type") not in LEGACY_POINT_FONTS:
            return match.group(0)
        body = match.group("body")
        font = FONTSIZE_RE.search(body)
        if font is None:
            return match.group(0)
        try:
            value = float(font.group("value"))
        except ValueError:
            return match.group(0)
        new_value = format_points(value * 4.0 / 3.0)
        changes.append("%s fontsize %s -> %s" %
                       (match.group("type"), font.group("value").strip(),
                        new_value))
        body = (body[:font.start("value")] + new_value
                + body[font.end("value"):])
        return match.group("open") + body + match.group("close")

    # Pair every closing tag with the nearest preceding opening tag. This
    # avoids treating a literal "<bsbPanel>" inside orchestra text (which can
    # appear in a string) as the panel start.
    pieces = []
    position = 0
    while True:
        close_start = text.find(PANEL_CLOSE, position)
        if close_start < 0:
            break
        candidates = list(PANEL_OPEN_RE.finditer(text, position, close_start))
        if not candidates:
            pieces.append(text[position:close_start + len(PANEL_CLOSE)])
            position = close_start + len(PANEL_CLOSE)
            continue

        opening_match = candidates[-1]
        opening = opening_match.group(0)
        body = text[opening_match.end():close_start]
        if not UNIT_ATTR_RE.search(opening):
            opening = opening[:-1].rstrip() + ' units="pt">'
            changes.append('units="pt"')
            body = OBJECT_RE.sub(convert_object, body)

        pieces.append(text[position:opening_match.start()])
        pieces.append(opening)
        pieces.append(body)
        pieces.append(PANEL_CLOSE)
        position = close_start + len(PANEL_CLOSE)

    pieces.append(text[position:])
    return "".join(pieces), changes


def iter_csd_files(paths):
    for path in paths:
        if os.path.isdir(path):
            for dirpath, _dirnames, filenames in os.walk(path):
                for name in sorted(filenames):
                    if name.endswith(".csd"):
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
                             "(default: the bundled examples)")
    args = parser.parse_args()

    if args.write and args.check:
        parser.error("--write and --check are mutually exclusive")

    paths = args.paths if args.paths else [DEFAULT_PATH]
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
        if migrated_text == text:
            continue

        migrated += 1
        change_count += len(changes)
        print("%s %s" % ("migrated" if args.write else "would migrate",
                         display_path(path)))
        for change in changes:
            print("  " + change)

        if args.write:
            with open(path, "w", encoding="utf-8", newline="") as handle:
                handle.write(migrated_text)

    verb = "Migrated" if args.write else "Would migrate"
    print("%s %d file(s), %d change(s); scanned %d, skipped %d." %
          (verb, migrated, change_count, scanned, skipped))
    return 0


if __name__ == "__main__":
    sys.exit(main())
