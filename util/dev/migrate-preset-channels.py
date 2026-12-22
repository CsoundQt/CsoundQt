#!/usr/bin/env python3

# Migrate legacy widget-preset reserved channel names in CSD files.
#
# CsoundQt previously exposed separate getter/setter channels for presets.
# They are now unified into two bidirectional channel names:
#
#   _PresetIndex   current preset's 0-based position in the preset order
#   _PresetName    current preset's name
#
# Old channel -> new channel:
#
#   _SetPresetIndex  -> _PresetIndex
#   _GetPresetIndex  -> _PresetIndex
#   _SetPreset       -> _PresetIndex
#   _GetPresetNumber -> _PresetIndex
#   _GetPresetName   -> _PresetName
#
# The replacement is done on whole identifiers only, so longer names and
# strings such as "_SetPresetIndex2" or "my_SetPreset" are left untouched.
# It applies to both Csound code strings and widget panel XML (<objectName>)
# as well as documentation labels, and preserves line endings and encoding.
#
# Usage:
#   python3 util/dev/migrate-preset-channels.py [FILE|DIR ...]
#   python3 util/dev/migrate-preset-channels.py --write [FILE|DIR ...]
#
# The default is a dry run that only reports what would change. Pass --write
# to modify the files. Without arguments all CSD files under src/Examples are
# scanned.

import argparse
import os
import re
import sys

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
DEFAULT_PATH = os.path.join(REPO_ROOT, "src", "Examples")

CHANNEL_MAP = {
    "_SetPresetIndex": "_PresetIndex",
    "_GetPresetIndex": "_PresetIndex",
    "_SetPreset": "_PresetIndex",
    "_GetPresetNumber": "_PresetIndex",
    "_GetPresetName": "_PresetName",
}
LEGACY_CHANNELS = sorted(CHANNEL_MAP, key=len, reverse=True)
CHANNEL_RE = re.compile(
    r"(?<![A-Za-z0-9_])(?P<name>%s)(?![A-Za-z0-9_])"
    % "|".join(re.escape(name) for name in LEGACY_CHANNELS)
)


def migrate_text(text):
    """Return (migrated_text, changes).

    changes is a list of human-readable strings describing each migrated
    channel name and its occurrence count. An empty list means no change.
    """
    counts = {}

    def replace(match):
        old_name = match.group("name")
        counts[old_name] = counts.get(old_name, 0) + 1
        return CHANNEL_MAP[old_name]

    migrated = CHANNEL_RE.sub(replace, text)
    changes = [
        "%s -> %s (%d)" % (old_name, CHANNEL_MAP[old_name], counts[old_name])
        for old_name in LEGACY_CHANNELS
        if old_name in counts
    ]
    return migrated, changes


def iter_csd_files(paths):
    for path in paths:
        if os.path.isdir(path):
            for dirpath, _dirnames, filenames in os.walk(path):
                for name in sorted(filenames):
                    if name.lower().endswith(".csd"):
                        yield os.path.join(dirpath, name)
        elif os.path.isfile(path):
            if path.lower().endswith(".csd"):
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

    paths = args.paths if args.paths else [DEFAULT_PATH]
    scanned = 0
    migrated = 0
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
        print("%s %s" % ("migrated" if args.write else "would migrate",
                         display_path(path)))
        for change in changes:
            print("  " + change)

        if args.write:
            with open(path, "w", encoding="utf-8", newline="") as handle:
                handle.write(migrated_text)

    verb = "Migrated" if args.write else "Would migrate"
    print("%s %d file(s); scanned %d, skipped %d." %
          (verb, migrated, scanned, skipped))
    return 0


if __name__ == "__main__":
    sys.exit(main())
