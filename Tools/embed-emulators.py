#!/usr/bin/env python3
#
# Puts the emulators into the Silicium app.
#
#     Tools/embed-emulators.py <Silicium.app> <emulator.app>...
#                                               (called by Tools/deploy-macos.sh)
#
# All bundles have been processed by macdeployqt before. The emulators go to
# Silicium.app/Contents/Helpers, where the Hub looks for them first. They are
# complete apps with a Dock icon of their own, but without a copy of Qt. They use
# the one of Silicium.
#
# macdeployqt lets the libraries find each other relative to the running program,
# which doesn't work for programs in different folders. Therefore, all references
# are changed to @rpath, and each program states where the libraries are.
#
# The script has to run before Silicium is signed. The bundles of the emulators
# are only read.

import os
import re
import shutil
import subprocess
import sys

OLD_PATH = "@executable_path/../Frameworks"
NEW_PATH = "@executable_path/../../../../Frameworks"

# Tells Qt where the plugins and QML modules are. The paths are relative to the
# Contents folder of the emulator.
QT_CONF = """[Paths]
Prefix = ../../..
Plugins = PlugIns
QmlImports = Resources/qml
"""


def fail(text):
    sys.exit("error: " + text)


def output(*args):
    return subprocess.run(args, capture_output=True, text=True, check=True).stdout


def binaries(folder):
    """Returns all programs and libraries in a folder"""

    result = []
    for path, _, files in os.walk(folder):
        for file in files:
            item = os.path.join(path, file)
            if not os.path.islink(item):
                with open(item, "rb") as f:
                    if f.read(4) in (b"\xcf\xfa\xed\xfe", b"\xca\xfe\xba\xbe"):
                        result.append(item)
    return result


def qt_files(contents):
    """Returns the paths of all files that belong to Qt"""

    result = set()
    for folder in ("Frameworks", "PlugIns", "Resources/qml"):
        for path, _, files in os.walk(os.path.join(contents, folder)):
            result.update(os.path.relpath(os.path.join(path, file), contents) for file in files)
    return result


def use_rpath(path):
    """Replaces the references to the folder of the running program"""

    args = []
    name = output("otool", "-D", path).splitlines()[1:]
    if name and name[0].startswith(OLD_PATH + "/"):
        args += ["-id", name[0].replace(OLD_PATH, "@rpath")]

    # A universal binary lists each reference once per architecture
    references = {line.split()[0] for line in output("otool", "-L", path).splitlines() if line.startswith("\t")}
    for reference in sorted(references):
        if reference.startswith(OLD_PATH + "/"):
            args += ["-change", reference, reference.replace(OLD_PATH, "@rpath")]

    if args:
        output("install_name_tool", *args, path)


def main():

    if len(sys.argv) < 3:
        sys.exit("usage: embed-emulators.py <Silicium.app> <emulator.app>...")

    contents = os.path.join(sys.argv[1], "Contents")
    helpers = os.path.join(contents, "Helpers")
    available = qt_files(contents)

    for source in sys.argv[2:]:

        app = os.path.basename(source.rstrip("/")).removesuffix(".app")
        source = os.path.join(source, "Contents")
        target = os.path.join(helpers, app + ".app", "Contents")

        # The emulator can only use what is there
        if missing := sorted(qt_files(source) - available):
            fail(f"{app} needs parts of Qt that Silicium.app doesn't contain:\n       "
                 + "\n       ".join(missing[:10])
                 + "\n       Link the library to the target silicium, too (Apps/CMakeLists.txt).")

        # Copy everything except Qt and the signature
        shutil.copytree(source, target, symlinks=True,
                        ignore=lambda path, names: {"Frameworks", "PlugIns", "_CodeSignature"} & set(names)
                        if path == source else {"qml"} & set(names))

        with open(os.path.join(target, "Resources", "qt.conf"), "w") as f:
            f.write(QT_CONF)

    # Let all binaries find the shared libraries
    for path in binaries(contents):
        use_rpath(path)

        if os.path.basename(os.path.dirname(path)) == "MacOS":
            rpath = NEW_PATH if path.startswith(helpers + os.sep) else OLD_PATH
            existing = set(re.findall(r"^\s+path (\S+) \(offset", output("otool", "-l", path), re.M))
            args = [arg for old in existing - {rpath} for arg in ("-delete_rpath", old)]
            if rpath not in existing:
                args += ["-add_rpath", rpath]
            if args:
                output("install_name_tool", *args, path)

    print(f"embedded {len(sys.argv) - 2} emulators")


main()
