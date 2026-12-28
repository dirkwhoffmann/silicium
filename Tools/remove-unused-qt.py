#!/usr/bin/env python3
#
# Removes the parts of Qt from an app bundle that the app doesn't use.
#
#     Tools/remove-unused-qt.py <bundle>        (called by Tools/deploy-macos.sh)
#
# macdeployqt copies everything that could be needed, such as all styles of the
# Qt controls, a virtual keyboard, and drivers for databases. This makes up about
# 60 MB per app.
#
# The script starts with the QML modules that the source code of the app imports,
# and follows their imports. All other modules are removed, and then all plugins
# and libraries that nothing refers to any more. It has to run before the bundle
# is signed.

import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The folders with the QML files of each app. Silicium contains the emulators,
# which use its copy of Qt (see embed-emulators.py).
SOURCES = {
    "Silicium": ["Apps/Silicium", "Apps/Shared", "Sulfur/qml", "Apps/SiC64", "Apps/SiAmiga", "Apps/Si2600"],
    "SiC64":    ["Apps/SiC64",    "Apps/Shared", "Sulfur/qml"],
    "SiAmiga":  ["Apps/SiAmiga",  "Apps/Shared", "Sulfur/qml"],
    "Si2600":   ["Apps/Si2600",   "Apps/Shared", "Sulfur/qml"]
}

# The style that is set in main.cpp, and the one it falls back to
STYLES = {"Fusion", "Basic"}

# Modules that are needed, although no QML file says so. The first one belongs to
# the file dialogs that Qt draws if there are no native ones.
REQUIRED = {"Qt.labs.folderlistmodel"}

# Modules that Qt refers to, but that are never loaded by the apps
UNUSED = re.compile(r"QtQuick\.(VirtualKeyboard|Pdf|NativeStyle|tooling)\b|QtQuick3D\.MaterialEditor\b")

# Types of plugins the apps don't use: widget styles, databases, on-screen
# keyboards, and the state of the network connection. The one for PDF images
# can't work, because macdeployqt doesn't add the library it needs.
UNUSED_PLUGINS = ["networkinformation", "platforminputcontexts", "sqldrivers", "styles",
                  "imageformats/libqpdf.dylib"]


def fail(text):
    sys.exit("error: " + text)


def is_unused(module):
    style = re.match(r"QtQuick\.Controls\.([A-Za-z0-9]+)", module)
    if style and style[1] not in STYLES | {"impl"}:
        return True
    return bool(UNUSED.match(module))


def imports(folder):
    """Returns the Qt modules that the QML files in a folder import"""

    result = set()
    for path, _, files in os.walk(folder):
        for file in files:
            if file.endswith(".qml"):
                with open(os.path.join(path, file), encoding="utf-8", errors="ignore") as f:
                    result.update(re.findall(r"^\s*import\s+(Qt[\w.]*|QML)", f.read(), re.M))
    return result


def main():

    if len(sys.argv) != 2:
        sys.exit("usage: remove-unused-qt.py <bundle>")

    bundle = sys.argv[1].rstrip("/")
    app = os.path.basename(bundle).removesuffix(".app")
    if app not in SOURCES:
        fail(f"unknown app: {app}")

    contents = os.path.join(bundle, "Contents")
    frameworks = os.path.join(contents, "Frameworks")
    plugins = os.path.join(contents, "PlugIns")
    qml = os.path.join(contents, "Resources/qml")

    # Find all QML modules in the bundle
    modules = {}
    for path, _, files in os.walk(qml):
        if "qmldir" in files:
            modules[os.path.relpath(path, qml).replace("/", ".")] = path

    # Collect the modules in use
    keep = set()
    todo = REQUIRED | {"QtQuick.Controls." + style for style in STYLES}
    for folder in SOURCES[app]:
        todo |= imports(os.path.join(ROOT, folder))

    for module in todo:
        if module not in modules:
            fail(f"{app} needs the QML module {module}, which is not in the bundle")
        if is_unused(module):
            fail(f"{app} imports {module}, which this script regards as unused")

    while todo:
        module = todo.pop()
        if module in keep or module not in modules or is_unused(module):
            continue
        keep.add(module)

        path = modules[module]
        with open(os.path.join(path, "qmldir")) as f:
            todo |= set(re.findall(r"^\s*(?:optional\s+|default\s+)*(?:import|depends)\s+([\w.]+)", f.read(), re.M))
        for name in os.listdir(path):
            folder = os.path.join(path, name)
            if name.endswith(".qml"):
                with open(folder, encoding="utf-8", errors="ignore") as f:
                    todo |= set(re.findall(r"^\s*import\s+(Qt[\w.]*|QML)", f.read(), re.M))

    # Remove the files of the other modules. The files of a module are the ones in
    # its folder and in all subfolders that aren't modules of their own. The
    # libraries are links to the PlugIns folder.
    libraries = set()
    for path, folders, files in os.walk(qml, topdown=False):

        owner = path
        while owner not in modules.values() and len(owner) > len(qml):
            owner = os.path.dirname(owner)
        module = os.path.relpath(owner, qml).replace("/", ".")

        for file in files:
            item = os.path.join(path, file)
            if module not in keep:
                os.remove(item)
            elif file.endswith(".dylib"):
                libraries.add(os.path.realpath(item))
            elif file.endswith(".qmltypes"):
                os.remove(item)    # Only used by development tools
        if not os.listdir(path):
            os.rmdir(path)

    # Remove the plugins
    for name in UNUSED_PLUGINS:
        path = os.path.join(plugins, name)
        if os.path.isdir(path):
            shutil.rmtree(path)
        elif os.path.exists(path):
            os.remove(path)
    quick = os.path.join(plugins, "quick")
    for file in os.listdir(quick):
        if os.path.realpath(os.path.join(quick, file)) not in libraries:
            os.remove(os.path.join(quick, file))

    # Remove the libraries nothing refers to
    def binary(name):
        path = os.path.join(frameworks, name)
        return os.path.join(path, name.removesuffix(".framework")) if name.endswith(".framework") else path

    def references(path):
        output = subprocess.run(["otool", "-L", path], capture_output=True, text=True, check=True).stdout
        result = set()
        for line in output.splitlines()[1:]:
            reference = line.split()[0]
            if not reference.startswith(("/usr/lib/", "/System/")):
                framework = re.search(r"([^/]+\.framework)/", reference)
                result.add(framework[1] if framework else os.path.basename(reference))
        return result

    used = set()
    todo = references(os.path.join(contents, "MacOS", app))
    for path, _, files in os.walk(plugins):
        for file in files:
            if file.endswith(".dylib"):
                todo |= references(os.path.join(path, file)) - {file}

    while todo:
        name = todo.pop()
        if name not in used:
            if not os.path.exists(binary(name)):
                fail(f"{app} needs {name}, which is not in the bundle")
            used.add(name)
            todo |= references(binary(name))

    count = 0
    for name in os.listdir(frameworks):
        if name not in used:
            path = os.path.join(frameworks, name)
            shutil.rmtree(path) if os.path.isdir(path) else os.remove(path)
            count += 1

    print(f"removed {len(modules) - len(keep)} of {len(modules)} QML modules "
          f"and {count} of {count + len(used)} libraries")


main()
