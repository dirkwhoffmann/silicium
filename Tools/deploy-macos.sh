#!/usr/bin/env bash
#
# Produces self-contained macOS app bundles that run on a machine without
# Homebrew or Qt installed.
#
# macdeployqt on its own is not enough for this project, for three reasons
# that each produced a bundle looking correct while being broken:
#
#   1. Qt comes from Homebrew's *split* formulae (qtbase, qtdeclarative, ...),
#      but a few modules macdeployqt chases -- QtSvg, QtPdf, QtVirtualKeyboard
#      -- live in formulae of their own. Without being told where to look it
#      cannot resolve them and leaves those plugins pointing outside.
#
#   2. It leaves an LC_RPATH of <brew prefix>/lib in the binaries it copies.
#      That entry is invisible to `otool -L`, so a scan of dependencies comes
#      back clean -- yet dependencies recorded as @rpath/... resolve through
#      it, and the app ends up loading a SECOND copy of Qt from Homebrew
#      beside the bundled one. Non-portable, and a stability hazard besides.
#
#   3. It modifies libraries after signing them, so the ad-hoc signature it
#      leaves behind fails `codesign --verify`.
#
# Everything below exists to close those three gaps and then to prove they
# are closed -- the verification is not decoration, it is the point. The
# script exits non-zero rather than hand back a bundle it could not confirm.
#
# Notarisation (--notarize) is bolted on as a final stage rather than folded
# into the signing above, and deliberately so. The hardened runtime that
# notarisation requires STRIPS every DYLD_* variable from the environment --
# and DYLD_PRINT_LIBRARIES is precisely the mechanism check 6 below uses to
# prove no second Qt is being loaded. Sign hardened up front and that check
# reads an empty log and reports a pass it never measured, which is the exact
# failure this script exists to prevent. So the bundle is proved first under
# an ad-hoc signature, and only then re-signed hardened for submission.
#
# Silicium contains the emulators in Contents/Helpers, so it is all a user needs.
# They share its copy of Qt (see embed-emulators.py). In addition, each emulator
# is available as a stand-alone app with a Qt of its own.
#
# After the notarisation, the script creates the files for the release page: one
# zip archive per app. Without --notarize there are no archives, because such
# bundles are not meant to be published.
#
# The build folder is brought up to date first, unless --no-build is given.
# Packaging an outdated build is not only a matter of shipping old code:
# macdeployqt reads the QML imports from the source tree, not from the binary.
# If the two differ, a module the binary needs may be missing in the bundle.
#
# Usage:  Tools/deploy-macos.sh [--no-build] [--no-smoke-test] [--out <dir>]
#                               [--notarize] [--identity <name>]
#                               [--keychain-profile <name>]
#                               [--entitlements <plist>]
#
# One-time credential setup for --notarize:
#
#     xcrun notarytool store-credentials silicium-notary-api \
#         --apple-id <your-apple-id> \
#         --team-id 3NG65ZLYW7 \
#         --password <app-specific-password>
#
# That password is an app-specific password generated at appleid.apple.com,
# NOT the Apple ID password itself. notarytool keeps it in the keychain, so
# it appears neither in this script nor in shell history afterwards.

set -euo pipefail

#
# Configuration
#

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$ROOT_DIR/build"
OUT_DIR="$BUILD_DIR/dist"
EMULATORS=(SiC64 SiAmiga Si2600)
APPS=(Silicium "${EMULATORS[@]}")

DO_BUILD=1
DO_SMOKE_TEST=1
DO_NOTARIZE=0

# Ad-hoc unless told otherwise, so the plain deploy path behaves exactly as
# it always has.
IDENTITY="${CODESIGN_IDENTITY:--}"
NOTARY_PROFILE="${NOTARY_PROFILE:-silicium-notary-api}"
ENTITLEMENTS=""

while [ $# -gt 0 ]; do
    case "$1" in
        --build)            DO_BUILD=1; shift ;;   # the default
        --no-build)         DO_BUILD=0; shift ;;
        --no-smoke-test)    DO_SMOKE_TEST=0; shift ;;
        --out)              OUT_DIR="$2"; shift 2 ;;
        --notarize)         DO_NOTARIZE=1; shift ;;
        --identity)         IDENTITY="$2"; shift 2 ;;
        --keychain-profile) NOTARY_PROFILE="$2"; shift 2 ;;
        --entitlements)     ENTITLEMENTS="$2"; shift 2 ;;
        # Prints the header block above. Driven off "is it still a comment"
        # rather than a hardcoded line range, which silently went stale the
        # first time that block grew.
        -h|--help)          awk 'NR>1 && /^#/ {sub(/^# ?/, ""); print; next} NR>1 {exit}' "$0"; exit 0 ;;
        *) echo "error: unknown option '$1' (try --help)" >&2; exit 2 ;;
    esac
done

# The machine apps (SiC64, SiAmiga, Si2600) are normally started by the Hub with a
# machine to open, and quit on their own without one. The launch checks
# therefore give them a showcase; otherwise they would be measuring that
# rather than the bundle. Si2600 gets a generated cartridge instead (see
# make_test_cartridge). Sets launch_args.
set_launch_args()
{
    case "$1" in
        SiC64)   launch_args=("$ROOT_DIR/Apps/Silicium/Showcases/Bundled/norah.rvm") ;;
        SiAmiga) launch_args=("$ROOT_DIR/Apps/Silicium/Showcases/Bundled/rink-a-dink.rvm") ;;
        Si2600)  launch_args=("$OUT_DIR/smoke-test.a26") ;;
        *)       launch_args=() ;;
    esac
}

# Writes a 4 KB cartridge with an endless loop: JMP $F000 at $F000, and the
# reset and interrupt vectors at $FFFC, which point there.
make_test_cartridge()
{
    {
        printf '\x4c\x00\xf0'
        head -c 4089 /dev/zero
        printf '\x00\xf0\x00\xf0'
    } > "$OUT_DIR/smoke-test.a26"
}

# Lists the binaries of a bundle with the oldest macOS version each one runs on
# ("27.0 Frameworks/..."), sorted by version. All files go into a few otool calls,
# because a call per file takes minutes. A universal binary has one line per
# architecture. Files that are not binaries are skipped.
list_min_macos()
{
    { find "$1/Contents" -type f -print0 | xargs -0 otool -l 2>/dev/null || true; } | awk -v root="$1/Contents/" '
        /^[^ \t].*:$/ { name = substr($0, 1, length($0) - 1); cmd = ""
                        if (index(name, root) == 1) name = substr(name, length(root) + 1) }
        $1 == "cmd"  { cmd = $2 }
        cmd == "LC_BUILD_VERSION" && $1 == "minos"        { print $2, name }
        cmd == "LC_VERSION_MIN_MACOSX" && $1 == "version" { print $2, name }' | sort -V
}

# Prints the version of a bundle in the form the app shows it ("0.9", "1.0b1").
bundle_version()
{
    plutil -extract CFBundleVersion raw "$1/Contents/Info.plist" \
        | sed -E 's/^([0-9]+\.[0-9]+)\.0(b|$)/\1\2/'
}

# Creates the archives for the release page in OUT_DIR: <app>-<version>.zip for
# each app. Sets ARCHIVES. ditto is used for the reason given at the submission
# below.
create_archives()
{
    local version app
    version="$(bundle_version "$OUT_DIR/Silicium.app")"
    [ -n "$version" ] || fail "could not determine the version of Silicium.app"

    ARCHIVES=()
    for app in "${APPS[@]}"; do
        ARCHIVES+=("$OUT_DIR/$app-$version.zip")
        ditto -c -k --sequesterRsrc --keepParent \
              "$OUT_DIR/$app.app" "$OUT_DIR/$app-$version.zip"
    done
}

# Unpacks an archive and runs a check on the app in it. The check is a function
# that gets the path of a bundle. Fails if there isn't exactly one app.
check_archive()
{
    local archive="$1" check="$2" tmp count=0 ok=1 bundle

    tmp="$(mktemp -d "$OUT_DIR/unpacked.XXXXXX")"
    if ditto -x -k "$archive" "$tmp"; then
        while IFS= read -r bundle; do
            count=$((count + 1))
            "$check" "$bundle" || ok=0
        done < <(find "$tmp" -maxdepth 2 -name '*.app')
    fi
    rm -rf "$tmp"

    [ "$ok" -eq 1 ] && [ "$count" -eq 1 ]
}

# The check for the release archives: signed, ticket stapled, and accepted by
# Gatekeeper.
is_notarized()
{
    codesign --verify --deep --strict "$1" 2>/dev/null \
        && xcrun stapler validate "$1" >/dev/null 2>&1 \
        && spctl -a -t exec "$1" 2>/dev/null
}

say()  { printf '\n\033[1m==> %s\033[0m\n' "$*"; }
info() { printf '    %s\n' "$*"; }
fail() { printf '\033[31merror: %s\033[0m\n' "$*" >&2; exit 1; }

#
# Locate the tools
#

BREW_PREFIX="$(brew --prefix 2>/dev/null || echo /opt/homebrew)"

MACDEPLOYQT="$(command -v macdeployqt || true)"
[ -n "$MACDEPLOYQT" ] || MACDEPLOYQT="$BREW_PREFIX/bin/macdeployqt"
[ -x "$MACDEPLOYQT" ] || fail "macdeployqt not found (looked in PATH and $BREW_PREFIX/bin)"

#
# Notarisation preflight
#
# Every one of these is checked before a single byte is built or copied.
# Submission is the slowest step in the script by an order of magnitude, and
# discovering a missing credential *after* it is a poor trade.
#

if [ "$DO_NOTARIZE" -eq 1 ]; then

    # Notarized bundles are meant to be published, and a debug build is much
    # too slow for that.
    build_type="$(sed -n 's/^CMAKE_BUILD_TYPE:[A-Z]*=//p' "$BUILD_DIR/CMakeCache.txt" 2>/dev/null || true)"
    [ "$build_type" = "Release" ] \
        || fail "--notarize needs a Release build, but the build type of $BUILD_DIR is '${build_type:-unknown}'.
       Change it with:
           cmake -S \"$ROOT_DIR\" -B \"$BUILD_DIR\" -DCMAKE_BUILD_TYPE=Release"

    xcrun --find notarytool >/dev/null 2>&1 \
        || fail "notarytool not found -- needs Xcode 13 or newer (xcode-select -p: $(xcode-select -p 2>&1))"
    xcrun --find stapler >/dev/null 2>&1 \
        || fail "stapler not found -- needs a full Xcode install, not just the Command Line Tools"

    # An ad-hoc signature has nothing tying it to a developer account, so the
    # service cannot notarise it. It would be accepted for submission and
    # rejected minutes later; better to say so now.
    if [ "$IDENTITY" = "-" ]; then
        avail="$(security find-identity -v -p codesigning 2>/dev/null \
                 | sed -n 's/.*"\(Developer ID Application[^"]*\)".*/\1/p' || true)"
        avail="${avail%%$'\n'*}"
        fail "--notarize needs a Developer ID Application identity.
       Pass --identity <name>, or set CODESIGN_IDENTITY.${avail:+
       Available on this machine: \"$avail\"}"
    fi

    case "$IDENTITY" in
        "Developer ID Application"*) ;;
        # Apple Development / Mac Developer certs sign fine but are rejected
        # by the notary service; only Developer ID is distributable outside
        # the App Store.
        *) info "warning: '$IDENTITY' does not look like a Developer ID Application identity" ;;
    esac

    # Captured, then matched: piping into `grep -q` under pipefail can report
    # an identity as missing while it sits right there in the list -- see the
    # hardened-runtime check in the verification stage.
    known_ids="$(security find-identity -v -p codesigning 2>/dev/null || true)"
    case "$known_ids" in
        *"$IDENTITY"*) ;;
        *) fail "signing identity not found in keychain: $IDENTITY" ;;
    esac

    if [ -n "$ENTITLEMENTS" ] && [ ! -f "$ENTITLEMENTS" ]; then
        fail "entitlements file not found: $ENTITLEMENTS"
    fi

    xcrun notarytool history --keychain-profile "$NOTARY_PROFILE" >/dev/null 2>&1 \
        || fail "no stored notary credentials for profile '$NOTARY_PROFILE'.
       Create them once with:
           xcrun notarytool store-credentials $NOTARY_PROFILE \\
               --apple-id <your-apple-id> --team-id 3NG65ZLYW7 \\
               --password <app-specific-password>"
fi

#
# Build
#

if [ "$DO_BUILD" -eq 1 ]; then
    say "Building"
    ninja -C "$BUILD_DIR" || fail "build failed"
fi

for app in "${APPS[@]}"; do
    [ -d "$BUILD_DIR/Apps/bin/$app.app" ] || \
        fail "$app.app not found in $BUILD_DIR/Apps/bin -- build first, or omit --no-build"
done

# An icon that is missing in the embedded font would show up as text
say "Checking the icon font"
"$SCRIPT_DIR/update-icon-font.py" --check || fail "the icon font is not up to date"

#
# Collect the Qt library paths
#
# Derived rather than hardcoded: the module a given framework lives in, and
# its version, both change from one Homebrew upgrade to the next. Every
# qt*/lib directory is offered, and macdeployqt takes what it needs.
#

LIBPATH_ARGS=()
for dir in "$BREW_PREFIX"/opt/qt*/lib; do
    [ -d "$dir" ] && LIBPATH_ARGS+=("-libpath=$dir")
done
[ ${#LIBPATH_ARGS[@]} -gt 0 ] || fail "no Qt library directories found under $BREW_PREFIX/opt"

say "Deploying to $OUT_DIR"
info "macdeployqt:  $MACDEPLOYQT"
info "build type:   $(sed -n 's/^CMAKE_BUILD_TYPE:[A-Z]*=//p' "$BUILD_DIR/CMakeCache.txt")"
info "Qt lib paths: ${#LIBPATH_ARGS[@]}"

# If the folder is open in the Finder, a .DS_Store may reappear while the folder
# is being deleted, which makes rm fail. A second attempt gets rid of it.
rm -rf "$OUT_DIR" 2>/dev/null || { sleep 1; rm -rf "$OUT_DIR"; }
mkdir -p "$OUT_DIR"
make_test_cartridge

#
# Strips every absolute rpath that points outside the bundle.
#
# System locations stay: /usr/lib and /System are present on every macOS
# install, so depending on them costs nothing. Anything else -- a Homebrew
# prefix, a path inside this source tree -- is a machine-specific escape
# hatch, and leaving it in is exactly how a bundle ends up quietly loading
# somebody else's Qt.
#
strip_foreign_rpaths()
{
    local bundle="$1" stripped=0

    while IFS= read -r bin; do

        file "$bin" 2>/dev/null | grep -q "Mach-O" || continue

        while IFS= read -r rpath; do

            case "$rpath" in
                /usr/lib*|/System/*|@*) continue ;;
                /*) ;;
                *) continue ;;
            esac

            if install_name_tool -delete_rpath "$rpath" "$bin" 2>/dev/null; then
                stripped=$((stripped + 1))
            fi

        done < <(otool -l "$bin" 2>/dev/null | awk '/LC_RPATH/{f=1} f&&/^ *path /{print $2; f=0}')

    done < <(find "$bundle" -type f)

    info "stripped $stripped foreign rpath entr$([ "$stripped" = 1 ] && echo y || echo ies)"
}

#
# Deploy each app
#

for app in "${APPS[@]}"; do

    say "$app.app"

    cp -R "$BUILD_DIR/Apps/bin/$app.app" "$OUT_DIR/"
    bundle="$OUT_DIR/$app.app"

    # Copying carries extended attributes along, and codesign refuses to sign
    # a bundle with "resource fork, Finder information, or similar detritus".
    xattr -cr "$bundle" 2>/dev/null || true

    # macdeployqt is noisy about optional Qt modules this project never
    # imports (Qt3D, QtStateMachine, ...). Those are expected; the checks at
    # the end decide whether the result is actually sound.
    #
    # Each folder with QML files needs a -qmldir argument. A module that is only
    # imported in a folder missing here is not bundled, and the app quits at once.
    info "running macdeployqt..."
    "$MACDEPLOYQT" "$bundle" \
        -qmldir="$ROOT_DIR/Apps" \
        -qmldir="$ROOT_DIR/Sulfur" \
        "${LIBPATH_ARGS[@]}" \
        > "$OUT_DIR/$app-macdeployqt.log" 2>&1 || true

    # macdeployqt adds many parts of Qt the apps never use
    info "removing unused parts of Qt..."
    "$SCRIPT_DIR/remove-unused-qt.py" "$bundle" || fail "could not trim $app.app"

    strip_foreign_rpaths "$bundle"

done

say "Putting the emulators into Silicium.app"
"$SCRIPT_DIR/embed-emulators.py" "$OUT_DIR/Silicium.app" \
    "$OUT_DIR/SiC64.app" "$OUT_DIR/SiAmiga.app" "$OUT_DIR/Si2600.app" \
    || fail "could not embed the emulators"

# Signed last: every edit above invalidates a signature made before it.
say "Signing"
for app in "${APPS[@]}"; do
    codesign --force --deep --sign "${CODESIGN_IDENTITY:--}" "$OUT_DIR/$app.app" 2>/dev/null \
        || fail "codesign failed for $app.app"
    info "$app.app"
done

#
# Verify
#

# Starts an app and checks which libraries it loads. The arguments are the name of
# the app, the bundle its libraries have to come from, and, for an emulator inside
# of that bundle, the path of its own bundle in there. Increases failures.
smoke_test()
{
    local app="$1" bundle="$2" inner="${3:-}" log pid n foreign

    set_launch_args "$app"

    log="$OUT_DIR/$app${inner:+-inside}-smoke.log"
    DYLD_PRINT_LIBRARIES=1 "$bundle$inner/Contents/MacOS/$app" "${launch_args[@]+"${launch_args[@]}"}" > "$log" 2>&1 &
    pid=$!
    sleep 6

    if kill -0 "$pid" 2>/dev/null; then
        printf '    ok    launches and stays up\n'
    else
        printf '    FAIL  exited within 6s (see %s)\n' "$log"; failures=$((failures + 1))
    fi
    kill -9 "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true

    # DYLD_PRINT_LIBRARIES emits one "dyld[pid]: <uuid> /path" line per
    # image, starting with the executable itself -- so a log without any
    # is not a clean bundle, it is a check that never ran. That happens
    # the moment the binary is signed with the hardened runtime, which
    # strips DYLD_* (and is why notarisation is staged after this point).
    # Reporting "ok" off an empty log would be worse than not looking.
    if ! grep -q 'dyld\[' "$log"; then
        printf '    FAIL  runtime library check did not run -- no dyld output in %s\n' "$log"
        printf '          (hardened runtime strips DYLD_*; this check must precede it)\n'
        failures=$((failures + 1))
    else
        # Libraries from Homebrew, the build folder, or another app. Others are
        # not a problem, e.g. macOS may load audio drivers from /Library. The
        # paths are searched with and without links resolved (e.g. /tmp).
        foreign="$(sed -n 's/^dyld\[[0-9]*\]: <[^>]*> //p' "$log" \
                   | grep -F -e "$BREW_PREFIX/" -e "$ROOT_DIR/" -e "$BUILD_DIR/" \
                             -e "$OUT_DIR/" -e "$(cd "$OUT_DIR" && pwd -P)/" \
                   | grep -vF -e "$bundle/" -e "$(cd "$bundle" && pwd -P)/" | sort -u || true)"
        if [ -z "$foreign" ]; then
            printf '    ok    loaded only its own libraries at runtime\n'
        else
            n=$(printf '%s\n' "$foreign" | wc -l | tr -d ' ')
            printf '    FAIL  loaded %s foreign libraries at runtime:\n' "$n"
            printf '%s\n' "$foreign" | sed 's/^/          /' | head -10
            failures=$((failures + 1))
        fi
    fi
}

say "Verifying"

failures=0

for app in "${APPS[@]}"; do

    bundle="$OUT_DIR/$app.app"
    printf '  %s\n' "$app.app"

    # 1. Qt was actually brought in
    n=$(ls "$bundle/Contents/Frameworks" 2>/dev/null | wc -l | tr -d ' ')
    if [ "$n" -gt 0 ]; then
        printf '    ok    %s frameworks bundled\n' "$n"
    else
        printf '    FAIL  no frameworks bundled\n'; failures=$((failures + 1))
    fi

    # 2. Nothing reaches outside the bundle any more -- see strip_foreign_rpaths
    #
    # The `|| true` matters: not matching is the outcome we want, but it makes
    # grep exit non-zero, which under `set -e` would abort the subshell and
    # leave this reporting a pass it never actually measured.
    n=$(find "$bundle" -type f | while read -r f; do
            file "$f" 2>/dev/null | grep -q "Mach-O" || continue
            otool -l "$f" 2>/dev/null | grep -A2 LC_RPATH | grep -q "$BREW_PREFIX" \
                && echo x || true
        done | wc -l | tr -d ' ')
    if [ "$n" -eq 0 ]; then
        printf '    ok    no rpaths into %s\n' "$BREW_PREFIX"
    else
        printf '    FAIL  %s binaries still carry an rpath into %s\n' "$n" "$BREW_PREFIX"
        failures=$((failures + 1))
    fi

    # 3. Direct dependencies of the executables are all inside the bundle
    n=$(otool -L "$bundle"/Contents/MacOS/* "$bundle"/Contents/Helpers/*/Contents/MacOS/* 2>/dev/null \
        | grep -c "^[[:space:]]*$BREW_PREFIX" || true)
    if [ "$n" -eq 0 ]; then
        printf '    ok    executable has no %s dependencies\n' "$BREW_PREFIX"
    else
        printf '    FAIL  executable still links %s libraries from %s\n' "$n" "$BREW_PREFIX"
        failures=$((failures + 1))
    fi

    # 4. The signature survived the rewriting
    if codesign --verify --deep --strict "$bundle" 2>/dev/null; then
        printf '    ok    signature valid\n'
    else
        printf '    FAIL  signature invalid\n'; failures=$((failures + 1))
    fi

    # 5. Nothing in the bundle needs a newer macOS than the app states.
    #    Homebrew builds its libraries for the macOS version it runs on, so an
    #    upgrade can raise the requirement without any change in this project.
    stated="$(plutil -extract LSMinimumSystemVersion raw "$bundle/Contents/Info.plist" 2>/dev/null || true)"
    versions="$(list_min_macos "$bundle")"
    needed="$(printf '%s\n' "$versions" | tail -n 1)"
    needed="${needed%% *}"

    if [ -z "$stated" ] || [ -z "$needed" ]; then
        printf '    FAIL  could not determine the required macOS version\n'
        failures=$((failures + 1))
    elif [ "$(printf '%s\n%s\n' "$stated" "$needed" | sort -V | tail -n 1)" = "$stated" ] \
        || [ "$stated" = "$needed.0" ] || [ "$stated.0" = "$needed" ]; then
        printf '    ok    runs on macOS %s (libraries need %s)\n' "$stated" "$needed"
    else
        printf '    FAIL  app states macOS %s, but these files need a newer version:\n' "$stated"
        printf '%s\n' "$versions" | while read -r v f; do
            if [ "$(printf '%s\n%s\n' "$stated" "$v" | sort -V | tail -n 1)" != "$stated" ]; then
                printf '          %s  %s\n' "$v" "$f"
            fi
        done
        printf '          (raise SILICIUM_MACOS_VERSION in CMakeLists.txt)\n'
        failures=$((failures + 1))
    fi

    # 6. The one check that reflects what dyld really does. The static checks
    #    above all passed once on a bundle that was loading a second Qt from
    #    Homebrew, so this is the one that settles it.
    if [ "$DO_SMOKE_TEST" -eq 1 ]; then

        smoke_test "$app" "$bundle"

        if [ "$app" = "Silicium" ]; then
            for emulator in "${EMULATORS[@]}"; do
                printf '  %s\n' "Silicium.app, $emulator.app inside"
                smoke_test "$emulator" "$bundle" "/Contents/Helpers/$emulator.app"
            done
        fi
    fi
done

echo
if [ "$failures" -gt 0 ]; then
    fail "$failures check(s) failed -- these bundles are NOT ready to ship"
fi

#
# Notarise
#
# Only now, with the bundles proved sound, is the ad-hoc signature replaced
# by a real one. Nothing below alters what the app loads; it changes who
# vouches for it.
#

#
# Signs a bundle from the inside out, with the hardened runtime.
#
# --deep is not used, despite appearing in the ad-hoc signing above. Apple
# documents it as a convenience for local testing: it applies one set of
# entitlements to every nested binary alike, and quietly skips anything it
# does not recognise as nested code. What the notary service actually
# requires is that an inner signature be final before the signature
# enclosing it is computed -- so each piece is signed explicitly, deepest
# first, which is precisely the order `find -depth` yields.
#
sign_hardened()
{
    local bundle="$1" signed=0 item app_args

    # Entitlements describe the running application, so they belong on the
    # apps and not on the libraries inside them.
    local ent_args=()
    if [ -n "$ENTITLEMENTS" ]; then
        ent_args=(--entitlements "$ENTITLEMENTS")
    fi

    while IFS= read -r item; do

        # Version aliases inside frameworks. Signing through them just signs
        # the same target twice under a second name.
        if [ -L "$item" ]; then continue; fi

        # The bundle itself goes last.
        if [ "$item" = "$bundle" ]; then continue; fi

        if [ -d "$item" ]; then
            case "$item" in
                *.framework|*.app|*.bundle) ;;
                *) continue ;;
            esac
        else
            # No pipe into grep here either: a SIGPIPE would read as "not
            # Mach-O" and silently skip signing a binary that needs it, which
            # surfaces only as an opaque rejection minutes later.
            case "$(file "$item" 2>/dev/null || true)" in
                *Mach-O*) ;;
                *) continue ;;
            esac
        fi

        # The emulators inside of Silicium
        app_args=()
        case "$item" in *.app) app_args=("${ent_args[@]+"${ent_args[@]}"}") ;; esac

        codesign --force --timestamp --options runtime \
                 "${app_args[@]+"${app_args[@]}"}" \
                 --sign "$IDENTITY" "$item" >/dev/null 2>&1 \
            || fail "codesign failed for ${item#"$bundle"/}"

        signed=$((signed + 1))

    done < <(find "$bundle" -depth)

    codesign --force --timestamp --options runtime \
             "${ent_args[@]+"${ent_args[@]}"}" \
             --sign "$IDENTITY" "$bundle" >/dev/null 2>&1 \
        || fail "codesign failed for $(basename "$bundle")"

    info "signed $signed nested item(s), then the bundle"
}

# Starts an app with its final signature. The arguments are the name of the app,
# its executable, and the log file. Increases nfailures.
launch_hardened()
{
    local app="$1" executable="$2" log="$3" pid

    set_launch_args "$app"

    "$executable" "${launch_args[@]+"${launch_args[@]}"}" > "$log" 2>&1 &
    pid=$!
    sleep 6

    if kill -0 "$pid" 2>/dev/null; then
        printf '    ok    launches hardened and stays up\n'
    else
        printf '    FAIL  exited within 6s under hardened runtime (see %s)\n' "$log"
        nfailures=$((nfailures + 1))
    fi
    kill -9 "$pid" 2>/dev/null || true
    wait "$pid" 2>/dev/null || true
}

if [ "$DO_NOTARIZE" -eq 1 ]; then

    say "Re-signing (hardened runtime, timestamped)"
    info "identity: $IDENTITY"
    if [ -n "$ENTITLEMENTS" ]; then info "entitlements: $ENTITLEMENTS"; fi

    for app in "${APPS[@]}"; do
        printf '  %s\n' "$app.app"
        sign_hardened "$OUT_DIR/$app.app"
    done

    #
    # Submit
    #
    # All apps ride in one archive: one submission means one wait rather than
    # several sequential ones.
    #
    # ditto, not zip(1): the frameworks are full of symlinks, and zip(1)
    # either follows or flattens them, producing an archive the service
    # rejects with a signature error that says nothing about the real cause.
    #

    say "Submitting to Apple"

    STAGE="$OUT_DIR/.notarize"
    ZIP="$OUT_DIR/notarize-submission.zip"
    SUBMIT_LOG="$OUT_DIR/notarize-submit.log"

    rm -rf "$STAGE" "$ZIP"
    mkdir -p "$STAGE"
    for app in "${APPS[@]}"; do
        ditto "$OUT_DIR/$app.app" "$STAGE/$app.app"
    done
    ditto -c -k --sequesterRsrc "$STAGE" "$ZIP"
    rm -rf "$STAGE"

    info "archive: $(du -h "$ZIP" | cut -f1)"
    info "profile: $NOTARY_PROFILE"
    info "this usually takes a few minutes..."

    # pipefail is set, so a notarytool failure survives the tee.
    if ! xcrun notarytool submit "$ZIP" \
              --keychain-profile "$NOTARY_PROFILE" \
              --wait 2>&1 | tee "$SUBMIT_LOG" | sed 's/^/    /'; then
        fail "notarytool submit failed (see $SUBMIT_LOG)"
    fi

    # `| head -1` would let head exit first and SIGPIPE sed, which pipefail
    # then turns into a failed assignment and set -e into an aborted script.
    # Taking the first line by parameter expansion has no such race.
    SUBMISSION_ID="$(sed -n 's/^ *id: *\([0-9a-fA-F-]\{8,\}\).*/\1/p' "$SUBMIT_LOG" || true)"
    SUBMISSION_ID="${SUBMISSION_ID%%$'\n'*}"
    NOTARY_STATUS="$(sed -n 's/^ *status: *\(.*[^ ]\) *$/\1/p' "$SUBMIT_LOG" | tail -1)"

    # "Invalid" is a completed submission that was rejected -- notarytool
    # itself exits 0 for it, so the status has to be read rather than
    # inferred from the exit code. The detail lives only in the log the
    # service keeps, which is why it is fetched here: without it a rejection
    # is a single unhelpful word.
    if [ "$NOTARY_STATUS" != "Accepted" ]; then
        if [ -n "$SUBMISSION_ID" ]; then
            xcrun notarytool log "$SUBMISSION_ID" \
                  --keychain-profile "$NOTARY_PROFILE" \
                  "$OUT_DIR/notarize-issues.json" >/dev/null 2>&1 || true
            info "issue log: $OUT_DIR/notarize-issues.json"
            sed -n 's/^ *"message" *: *"\(.*\)",\{0,1\}$/      - \1/p' \
                "$OUT_DIR/notarize-issues.json" 2>/dev/null | sort -u | head -10 || true
        fi
        fail "notarisation status: ${NOTARY_STATUS:-unknown} -- not stapling"
    fi

    info "accepted (submission $SUBMISSION_ID)"

    #
    # Staple
    #
    # Stapling attaches the ticket to the bundle itself, so the first launch
    # works on a machine that is offline or behind a firewall that blocks
    # Apple's OCSP endpoints. Without it the app is still notarised, but
    # Gatekeeper has to reach the network to find that out.
    #

    say "Stapling"

    for app in "${APPS[@]}"; do
        xcrun stapler staple "$OUT_DIR/$app.app" >/dev/null 2>&1 \
            || fail "stapler failed for $app.app"
        printf '    ok    %s.app\n' "$app"
    done

    #
    # Verify what Gatekeeper will actually conclude
    #

    say "Verifying notarisation"

    nfailures=0

    for app in "${APPS[@]}"; do

        bundle="$OUT_DIR/$app.app"
        printf '  %s\n' "$app.app"

        if codesign --verify --deep --strict "$bundle" 2>/dev/null; then
            printf '    ok    signature valid\n'
        else
            printf '    FAIL  signature invalid after stapling\n'; nfailures=$((nfailures + 1))
        fi

        # Captured whole, then matched -- deliberately NOT piped into
        # `grep -q`. grep -q exits the instant it matches, codesign is then
        # killed by SIGPIPE partway through its remaining output, and
        # `set -o pipefail` faithfully reports the pipeline as failed (141).
        # The match succeeds and the check still says FAIL. This check did
        # exactly that, on bundles Apple had already notarised -- which it
        # cannot do without this very flag. Same trap as the identity check
        # in the preflight; both are written this way for the same reason.
        cs_desc="$(codesign -d --verbose=2 "$bundle" 2>&1 || true)"
        case "$cs_desc" in
            *flags=*runtime*) printf '    ok    hardened runtime enabled\n' ;;
            *) printf '    FAIL  hardened runtime flag missing\n'; nfailures=$((nfailures + 1)) ;;
        esac

        if xcrun stapler validate "$bundle" >/dev/null 2>&1; then
            printf '    ok    ticket stapled\n'
        else
            printf '    FAIL  no valid ticket stapled\n'; nfailures=$((nfailures + 1))
        fi

        # The verdict that matters. Anything other than "Notarized Developer
        # ID" means a user double-clicking this gets a warning.
        src="$(spctl -a -t exec -vv "$bundle" 2>&1 | sed -n 's/^source=//p' || true)"
        src="${src%%$'\n'*}"
        if [ "$src" = "Notarized Developer ID" ]; then
            printf '    ok    Gatekeeper: %s\n' "$src"
        else
            printf '    FAIL  Gatekeeper: %s\n' "${src:-rejected}"; nfailures=$((nfailures + 1))
        fi

        # The hardened runtime enables library validation, which the ad-hoc
        # signature did not. That can break loading in ways nothing above
        # would show, so the launch is repeated against the finished article.
        # (DYLD_PRINT_LIBRARIES is stripped now -- the library-origin check
        # was made earlier, while it still worked.)
        if [ "$DO_SMOKE_TEST" -eq 1 ]; then

            launch_hardened "$app" "$bundle/Contents/MacOS/$app" "$OUT_DIR/$app-smoke-hardened.log"

            if [ "$app" = "Silicium" ]; then
                for emulator in "${EMULATORS[@]}"; do
                    printf '  %s\n' "Silicium.app, $emulator.app inside"
                    launch_hardened "$emulator" \
                                    "$bundle/Contents/Helpers/$emulator.app/Contents/MacOS/$emulator" \
                                    "$OUT_DIR/$emulator-inside-smoke-hardened.log"
                done
            fi
        fi
    done

    echo
    if [ "$nfailures" -gt 0 ]; then
        fail "$nfailures notarisation check(s) failed -- these bundles are NOT ready to ship"
    fi

    rm -f "$ZIP"

    #
    # Create the archives for the release page
    #

    say "Creating the release archives"

    create_archives

    for archive in "${ARCHIVES[@]}"; do

        if check_archive "$archive" is_notarized; then
            printf '    ok    %s (%s)\n' "$(basename "$archive")" \
                   "$(du -h "$archive" | cut -f1 | tr -d ' ')"
        else
            fail "$(basename "$archive") does not contain the notarized app"
        fi
    done
fi

say "Done"
info "Bundles: $OUT_DIR"
du -sh "$OUT_DIR"/*.app | sed 's/^/    /'
if [ "$DO_NOTARIZE" -eq 1 ]; then
cat <<EOF

    Upload the zip files in this folder to the release page. Silicium.app
    contains the three emulators. The other archives are for users who only
    want a single emulator.

    Signed with "$IDENTITY", notarized and stapled. They open by
    double-click on any Mac running macOS $(plutil -extract LSMinimumSystemVersion raw "$OUT_DIR/Silicium.app/Contents/Info.plist") or later --
    no quarantine flag to clear, and no right-click-Open dance.

    To confirm on the target machine before handing it out:

        spctl -a -t exec -vv /path/to/Silicium.app
EOF
else
cat <<EOF

    Silicium.app contains the three emulators. The other bundles are the
    stand-alone versions.

    They are ad-hoc signed, not notarized. On the target machine, clear the
    quarantine flag once after copying:

        xattr -dr com.apple.quarantine /path/to/Silicium.app
        xattr -dr com.apple.quarantine /path/to/SiC64.app
        xattr -dr com.apple.quarantine /path/to/SiAmiga.app
        xattr -dr com.apple.quarantine /path/to/Si2600.app

    To produce bundles that open by double-click instead, re-run with:

        Tools/deploy-macos.sh --notarize --identity "Developer ID Application: ..."
EOF
fi
