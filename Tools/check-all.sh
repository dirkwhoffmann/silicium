#!/bin/bash
#
# Checks all emulators: shared source copies, core tests, Mac apps, and Silicium.
#
#     check-all.sh [step ...]      Steps: copies cores apps silicium (default: all)
#
# The script expects the vAmiga, virtualc64, tiara2600, and silicium folders next
# to each other. Build products go to $BUILD_DIR (default: in the temp folder),
# so the source trees stay as they are.

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BUILD_DIR=${BUILD_DIR:-${TMPDIR:-/tmp}/check-all}
STEPS=${*:-copies cores apps silicium}
FAILED=()

mkdir -p "$BUILD_DIR"

# Runs a command and records whether it has succeeded: run <name> <command ...>
run() {

    local name=$1; shift
    local log="$BUILD_DIR/$name.log"

    if "$@" > "$log" 2>&1; then
        printf '  ok      %s\n' "$name"
    else
        printf '  FAILED  %s (see %s)\n' "$name" "$log"
        FAILED+=("$name")
    fi
}

# Compares folders that are meant to be copies of each other: same <folder> <folder ...>
same() {

    local first=$1; shift

    for other in "$@"; do
        run "copy-${other//\//-}" diff -r -q -x .DS_Store -x .git "$ROOT/$first" "$ROOT/$other"
    done
}

check_copies() {

    echo "Shared source copies"

    same vAmiga/GUI/swiftlib virtualc64/GUI/swiftlib tiara2600/GUI/swiftlib
    same vAmiga/GUI/mtlib virtualc64/GUI/mtlib tiara2600/GUI/mtlib
    same vAmiga/Core/corelib virtualc64/VCCore/corelib tiara2600/TICore/corelib silicium/Cores/corelib
    same vAmiga/Core/utlib virtualc64/VCCore/utlib tiara2600/TICore/utlib silicium/Cores/utlib
    same vAmiga/GUI/Input/rilib virtualc64/GUI/Input/rilib tiara2600/GUI/Input/rilib silicium/Apps/Shared/rilib

    # Silicium's cores. Its top-level CMake files differ on purpose.
    for pair in "vAmiga/Core VACore" "virtualc64/VCCore VCCore" "tiara2600/TICore TICore"; do

        set -- $pair
        run "copy-silicium-$2" diff -r -q -x .DS_Store -x CMakeLists.txt \
        -x corelib -x utlib -x rvlib "$ROOT/$1" "$ROOT/silicium/Cores/$2"
    done
}

check_cores() {

    echo "Cores"

    for pair in "vAmiga/Core VACore" "virtualc64/VCCore VCCore" "tiara2600/TICore TICore"; do

        set -- $pair
        run "configure-$2" cmake -S "$ROOT/$1" -B "$BUILD_DIR/$2" -DCMAKE_BUILD_TYPE=Release
        run "build-$2" cmake --build "$BUILD_DIR/$2" --parallel
        run "test-$2" ctest --test-dir "$BUILD_DIR/$2" --output-on-failure
    done
}

# Builds an Xcode scheme and restores the user data which xcodebuild modifies
xcode() {

    local dir=$1 project=$2 scheme=$3
    local userdata="$ROOT/$dir/$project/project.xcworkspace/xcuserdata"
    local backup="$BUILD_DIR/xcuserdata-$dir"

    rm -rf "$backup"
    [ -d "$userdata" ] && cp -Rp "$userdata" "$backup"

    run "app-$dir" xcodebuild -project "$ROOT/$dir/$project" -scheme "$scheme" \
    -configuration Debug -derivedDataPath "$BUILD_DIR/xcode-$dir" build

    if [ -d "$backup" ]; then rm -rf "$userdata" && cp -Rp "$backup" "$userdata"; fi
}

check_apps() {

    echo "Mac apps"

    xcode vAmiga vAmiga.xcodeproj vAmiga
    xcode virtualc64 VirtualC64.xcodeproj VirtualC64
    xcode tiara2600 Tiara.xcodeproj Tiara
}

check_silicium() {

    echo "Silicium"

    run "configure-silicium" cmake -S "$ROOT/silicium" -B "$BUILD_DIR/silicium"
    run "build-silicium" cmake --build "$BUILD_DIR/silicium" --parallel
}

for step in $STEPS; do
    case $step in
        copies|cores|apps|silicium) check_$step ;;
        *) echo "Unknown step: $step"; exit 2 ;;
    esac
done

if [ ${#FAILED[@]} -eq 0 ]; then echo "All checks passed"; else echo "${#FAILED[@]} check(s) failed"; exit 1; fi
