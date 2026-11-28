#!/usr/bin/env python3

# Update the pinned upstream revisions in installers/Linux/build-appimage.sh.
#
# The AppImage build pins three moving upstream sources:
#   * csound           (the develop branch)
#   * csound-plugins   (the master branch)
#   * csound-manual    (sha256 of csound7-manual-offline.zip from the "latest"
#                       GitHub release)
#
# The same information is printed by util/latest-commits.sh; this script also
# rewrites the defaults in the build script.
#
# JSUSFX_COMMIT is intentionally not touched here: jsusfx is pinned separately
# and is not part of the three sources above.
#
# Usage:
#   util/dev/appimage-update.py                  # update in place
#   util/dev/appimage-update.py --check          # report stale pins, don't write
#   util/dev/appimage-update.py --dry-run        # show the diff, don't write
#   util/dev/appimage-update.py --file path/to/build-appimage.sh
#
# Individual pins can be overridden with --csound, --plugins and
# --manual-sha256. This is useful to pin a specific upstream commit instead of
# the branch head.

import argparse
import difflib
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(HERE))
DEFAULT_BUILD_SCRIPT = os.path.join(
    REPO_ROOT, "installers", "Linux", "build-appimage.sh"
)

CSOUND_REPO = "https://github.com/csound/csound.git"
CSOUND_BRANCH = "develop"
CSOUND_PLUGINS_REPO = "https://github.com/csound-plugins/csound-plugins"
CSOUND_PLUGINS_BRANCH = "master"
MANUAL_RELEASE_API = "https://api.github.com/repos/csound/manual/releases/tags/latest"
MANUAL_ASSET_NAME = "csound7-manual-offline.zip"

# (name, regular expression, expected value length). Each expression keeps the
# text around the value intact so the ${VAR:-...} defaults stay usable as
# environment overrides.
PINS = (
    (
        "csound",
        re.compile(
            r'^(CSOUND_COMMIT="\$\{CSOUND_COMMIT:-)([0-9a-f]{40})(\}")$', re.MULTILINE
        ),
        40,
    ),
    (
        "csound-plugins",
        re.compile(
            r'^(CSOUND_PLUGINS_COMMIT="\$\{CSOUND_PLUGINS_COMMIT:-)'
            r'([0-9a-f]{40})(\}")$',
            re.MULTILINE,
        ),
        40,
    ),
    (
        "manual",
        re.compile(r'^(MANUAL_SHA256=")([0-9a-f]{64})("\s*)$', re.MULTILINE),
        64,
    ),
)


class UpdateError(Exception):
    pass


def latest_commit(url, branch):
    """Return the head commit of a public git branch."""
    try:
        result = subprocess.run(
            ["git", "ls-remote", url, "refs/heads/" + branch],
            capture_output=True,
            text=True,
            check=True,
        )
    except FileNotFoundError:
        raise UpdateError("git is not installed")
    except subprocess.CalledProcessError as error:
        message = error.stderr.strip() or error.stdout.strip()
        raise UpdateError(
            f"git ls-remote failed for {url} ({branch}): "
            f"{message or 'unknown error'}"
        )
    for line in result.stdout.splitlines():
        commit, ref = line.split("\t", 1)
        if ref == "refs/heads/" + branch:
            return commit
    raise UpdateError(f"no commit found for {url} (branch {branch})")


def latest_manual_sha256():
    """Return the sha256 of the offline manual in the latest release."""
    request = urllib.request.Request(
        MANUAL_RELEASE_API,
        headers={
            "Accept": "application/vnd.github+json",
            "User-Agent": "CsoundQt-appimage-update",
        },
    )
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            release = json.load(response)
    except urllib.error.URLError as error:
        raise UpdateError(f"cannot query the manual release: {error}")
    except (ValueError, TimeoutError) as error:
        raise UpdateError(f"invalid manual release response: {error}")

    for asset in release.get("assets", []):
        if asset.get("name") != MANUAL_ASSET_NAME:
            continue
        digest = asset.get("digest") or ""
        if digest.startswith("sha256:"):
            return digest[len("sha256:") :]
        raise UpdateError(f"the {MANUAL_ASSET_NAME} asset has no sha256 digest")
    raise UpdateError(f"the latest manual release has no {MANUAL_ASSET_NAME} asset")


def read_pins(path):
    """Return {name: current value} for all pins in the build script."""
    try:
        with open(path, encoding="utf-8") as file:
            text = file.read()
    except OSError as error:
        raise UpdateError(f"cannot read {path}: {error}")

    current = {}
    for name, pattern, _length in PINS:
        matches = pattern.findall(text)
        if len(matches) != 1:
            raise UpdateError(
                f"expected exactly one {name} pin in {path}, found {len(matches)}"
            )
        current[name] = matches[0][1]
    return current


def replace_pins(text, values):
    """Return text with the pins replaced by the given values."""
    updated = text
    for name, pattern, _length in PINS:
        new_text, count = pattern.subn(
            lambda match, value=values[name]: match.group(1) + value + match.group(3),
            updated,
        )
        if count != 1:
            raise UpdateError(f"expected exactly one {name} pin, found {count}")
        updated = new_text
    return updated


def validate_value(name, value, length):
    if not re.fullmatch(rf"[0-9a-f]{{{length}}}", value):
        raise UpdateError(
            f"{name} must be a full {length}-character lowercase hex value"
        )
    return value


def parse_args():
    parser = argparse.ArgumentParser(
        description="Update the upstream revisions pinned by the AppImage "
        "build script.",
        epilog="JSUSFX_COMMIT is pinned separately and is not updated.",
    )
    parser.add_argument(
        "--file",
        default=DEFAULT_BUILD_SCRIPT,
        help="build script to update (default: %(default)s)",
    )
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument(
        "--check",
        action="store_true",
        help="report stale pins and exit 1 if anything would change",
    )
    mode.add_argument(
        "--dry-run", action="store_true", help="print the diff without writing the file"
    )
    parser.add_argument(
        "--csound",
        metavar="SHA",
        help="pin csound to this commit instead of the develop branch head",
    )
    parser.add_argument(
        "--plugins",
        metavar="SHA",
        help="pin csound-plugins to this commit instead of the master branch head",
    )
    parser.add_argument(
        "--manual-sha256",
        metavar="SHA256",
        help="pin the manual to this checksum instead of the latest release",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    path = os.path.abspath(args.file)

    try:
        current = read_pins(path)
        latest = {
            "csound": args.csound or latest_commit(CSOUND_REPO, CSOUND_BRANCH),
            "csound-plugins": args.plugins
            or latest_commit(CSOUND_PLUGINS_REPO, CSOUND_PLUGINS_BRANCH),
            "manual": args.manual_sha256 or latest_manual_sha256(),
        }
        for name, _pattern, length in PINS:
            validate_value(name, latest[name], length)

        changes = [
            name for name, _pattern, _length in PINS if current[name] != latest[name]
        ]

        if args.check:
            if not changes:
                print("All pins are up to date.")
                return 0
            for name in changes:
                print(f"{name:<16} {current[name]} -> {latest[name]}")
            print("Run util/dev/appimage-update.py to update the pins.")
            return 1

        if not changes:
            print(f"All pins are up to date, {path} not changed.")
            return 0

        with open(path, encoding="utf-8") as file:
            text = file.read()
        updated = replace_pins(text, latest)

        if args.dry_run:
            sys.stdout.writelines(
                difflib.unified_diff(
                    text.splitlines(keepends=True),
                    updated.splitlines(keepends=True),
                    fromfile=path,
                    tofile=path + " (updated)",
                )
            )
            return 0

        with open(path, "w", encoding="utf-8") as file:
            file.write(updated)
        for name in changes:
            print(f"{name:<16} {current[name]} -> {latest[name]}")
        print(f"Updated {path}.")
        return 0
    except UpdateError as error:
        print(f"error: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
