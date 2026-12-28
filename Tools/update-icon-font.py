#!/usr/bin/env python3
#
# Creates the icon font that is built into the apps.
#
#     Tools/update-icon-font.py            Creates the font
#     Tools/update-icon-font.py --check    Only checks that no icon is missing
#
# The complete font (Material Symbols) contains thousands of icons and takes up
# 15 MB. This script creates a small version with just the icons used in the
# source code:
#
#     Sulfur/resources/fonts-full/   the complete font, not a part of the apps
#     Sulfur/resources/fonts/        the small font, embedded into the apps
#
# Run the script after using a new icon and commit the small font. Without that,
# the app shows the name of the icon as text. Tools/deploy-macos.sh does the check
# before it packages the apps.
#
# An icon is written as its name (e.g., "chevron_right"), which the font turns
# into a picture. The script searches for text in quotation marks that equals the
# name of an icon, in lowercase or uppercase letters, because the font accepts
# both. It also finds words that are not meant as an icon, which does no harm. It
# can't find names that are put together from several parts.
#
# The script needs fontTools (brew install fonttools).

import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FULL = os.path.join(ROOT, "Sulfur/resources/fonts-full/MaterialSymbolsRounded.ttf")
SMALL = os.path.join(ROOT, "Sulfur/resources/fonts/MaterialSymbolsRounded.ttf")
FOLDERS = ["Apps", "Sulfur"]


def import_fonttools():
    """Imports fontTools. Homebrew installs it for its own Python version only,
    so if this one doesn't have it, the script continues with that version."""

    try:
        import fontTools  # noqa: F401
        return
    except ImportError:
        pass

    from shutil import which
    tool = which("pyftsubset") or "/opt/homebrew/bin/pyftsubset"

    if os.path.exists(tool) and "UPDATE_ICON_FONT" not in os.environ:
        with open(tool, errors="ignore") as f:
            first = f.readline().strip()
        if first.startswith("#!") and os.path.exists(first[2:].split()[0]):
            os.environ["UPDATE_ICON_FONT"] = "1"
            python = first[2:].split()
            os.execv(python[0], python + [os.path.abspath(__file__)] + sys.argv[1:])

    sys.exit("error: fontTools not found (install it with: brew install fonttools)")


def icons(path):
    """Returns the icons of a font (name -> glyph) and the glyphs of the letters
    that the names consist of."""

    from fontTools.ttLib import TTFont
    font = TTFont(path)

    letters = {}
    for code, glyph in font.getBestCmap().items():
        if code < 128:
            letters.setdefault(glyph, chr(code).lower())

    result = {}
    for lookup in font["GSUB"].table.LookupList.Lookup:
        for table in lookup.SubTable:
            table = getattr(table, "ExtSubTable", table)
            for first, ligatures in getattr(table, "ligatures", {}).items():
                for ligature in ligatures:
                    parts = [first] + ligature.Component
                    if all(part in letters for part in parts):
                        name = "".join(letters[part] for part in parts)
                        result[name] = ligature.LigGlyph

    return result, set(letters)


def used_names(known):
    """Returns the names of all icons that appear in the source code."""

    result = set()
    for folder in FOLDERS:
        for path, _, files in os.walk(os.path.join(ROOT, folder)):
            for file in files:
                if file.endswith((".qml", ".js", ".cpp", ".h")):
                    with open(os.path.join(path, file), encoding="utf-8", errors="ignore") as f:
                        result.update(re.findall(r"[\"']([a-z0-9_]+)[\"']", f.read().lower()))
    return result & known


def main():

    if sys.argv[1:] not in ([], ["--check"]):
        sys.exit("usage: update-icon-font.py [--check]")

    import_fonttools()
    full, letters = icons(FULL)
    used = used_names(set(full))

    if sys.argv[1:] == ["--check"]:

        present = icons(SMALL)[0] if os.path.exists(SMALL) else {}
        if missing := sorted(used - set(present)):
            sys.exit("error: icons missing in the embedded font: " + ", ".join(missing) +
                     "\n       Run Tools/update-icon-font.py and build the apps again.")
        print(f"The embedded font contains all {len(used)} icons in use")
        return

    # Without closure, the tool only keeps the glyphs that are listed here.
    # Otherwise it would add all icons whose names consist of the kept letters.
    glyphs = letters | {full[name] for name in used}
    subprocess.run([sys.executable, "-m", "fontTools.subset", FULL,
                    "--output-file=" + SMALL,
                    "--glyphs=" + ",".join(sorted(glyphs)),
                    "--unicodes=U+0020-007E",
                    "--no-layout-closure",
                    "--layout-features=*",
                    "--name-IDs=*",
                    "--notdef-outline",
                    "--glyph-names"], check=True)

    if missing := sorted(used - set(icons(SMALL)[0])):
        sys.exit("error: the new font lacks " + ", ".join(missing))

    print(f"{len(used)} of {len(full)} icons, {os.path.getsize(SMALL) // 1024} KB")
    print(", ".join(sorted(used)))


main()
