# Silicium consists of four applications:
#
# Silicium – Main application
#
#   This is the application users launch first. It organizes virtual machines in
#   a library and provides settings that can be shared across emulator instances.
#   Virtual machines are started through the hub, which launches the appropriate
#   emulator backend as a separate process.
#
# SiC64 – Commodore 64 backend
#
#   This application is the Commodore 64 emulator. It is based on the VirtualC64
#   core, which was originally developed over many years as a standalone macOS
#   application.
#
# SiAmiga – Commodore Amiga backend
#
#   This application is the Commodore Amiga emulator. It is based on the vAmiga
#   core, which was originally developed over many years as a standalone macOS
#   application.
#
# Si2600 – Atari 2600 backend
#
#   This application is the Atari 2600 emulator. It is based on the Tiara core.

#
# Version
#
# The single place the application's version is stated. It reaches the code
# through the generated version.h (included by config.h) and the bundles
# through the Info.plist properties below, so the number in the About box and
# the one macOS reports come from the same source and cannot drift.
#
# This is the app version. The emulator cores version themselves separately
# (see Cores/VCCore/vcconfig.h).

set(SI_VERSION_MAJOR    0)
set(SI_VERSION_MINOR    9)
set(SI_VERSION_SUBMINOR 0)
set(SI_VERSION_BETA     0)

# @ONLY: the template contains no ${...} of its own, and restricting
# substitution to @VAR@ keeps it that way if C++ preprocessor text is ever
# added to it.
configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/version.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/version.h"
        @ONLY)

#
# Bundle metadata
#
# CFBundleShortVersionString has to be one to three dot-separated integers, so
# the beta suffix that AppController::version() appends (e.g., "1.0b1") cannot
# go in it. The numeric part goes there, and the beta rides along in
# CFBundleVersion, which is free-form.

set(SI_VERSION "${SI_VERSION_MAJOR}.${SI_VERSION_MINOR}.${SI_VERSION_SUBMINOR}")
set(SI_BUILD_VERSION "${SI_VERSION}")
if(SI_VERSION_BETA GREATER 0)
    set(SI_BUILD_VERSION "${SI_VERSION}b${SI_VERSION_BETA}")
endif()

message(STATUS "Silicium version: ${SI_BUILD_VERSION}")

# Reverse-DNS identifier taken from the author's domain, which appears in every
# source header. Without this CMake falls back to "com.yourcompany.<target>",
# a placeholder that macOS would happily treat as the app's permanent identity
# -- it keys Gatekeeper, TCC permissions and Launch Services.
set(SI_BUNDLE_PREFIX "de.dirkwhoffmann")

set(SI_COPYRIGHT "Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de")

# Icons, images, sounds, Roms, and other content shared by all apps
set(SI_ASSETS_DIR "${PROJECT_SOURCE_DIR}/Assets")

# Gives a bundle the Icon Composer icon Assets/icons/<icon>.icon.
#
# macOS Tahoe puts every icon that is not one of those into a gray container,
# so the icon is compiled into an asset catalog with actool and the catalog is
# shipped in the bundle. actool also writes an .icns of the same name for older
# systems. Qt's stock Info.plist has no CFBundleIconName, which is the key that
# makes the system look the icon up in the catalog, so it is added after
# linking. Nothing happens on other platforms.
function(si_app_icon target icon)

    if(NOT APPLE)
        return()
    endif()

    set(source "${SI_ASSETS_DIR}/icons/${icon}.icon")
    set(output "${CMAKE_CURRENT_BINARY_DIR}/${icon}")

    set(deployment "${CMAKE_OSX_DEPLOYMENT_TARGET}")

    # Only Xcode 26 and newer can compile an Icon Composer icon. With an older
    # actool (e.g., on a CI runner) the catalog would not be produced and the
    # build would fail when it copies the missing file into the bundle. So
    # try it once while configuring, and build without the custom icon if it
    # does not work.
    if(NOT DEFINED SI_ACTOOL_COMPILES_ICONS)

        set(probe "${CMAKE_BINARY_DIR}/actool-probe")
        file(REMOVE_RECURSE "${probe}")
        file(MAKE_DIRECTORY "${probe}")

        execute_process(
            COMMAND xcrun actool "${source}"
                    --compile "${probe}"
                    --output-format human-readable-text
                    --output-partial-info-plist "${probe}/partial.plist"
                    --app-icon ${icon} --include-all-app-icons
                    --enable-on-demand-resources NO
                    --development-region en --target-device mac --platform macosx
                    --minimum-deployment-target "${deployment}"
            RESULT_VARIABLE probe_result
            OUTPUT_QUIET ERROR_QUIET)

        if(probe_result EQUAL 0 AND EXISTS "${probe}/Assets.car")
            set(SI_ACTOOL_COMPILES_ICONS TRUE CACHE INTERNAL "")
        else()
            set(SI_ACTOOL_COMPILES_ICONS FALSE CACHE INTERNAL "")
        endif()
    endif()

    if(NOT SI_ACTOOL_COMPILES_ICONS)
        message(WARNING "This actool cannot compile Icon Composer icons (needs Xcode 26 or newer). The apps are built without a custom icon.")
        return()
    endif()

    file(GLOB_RECURSE icon_files CONFIGURE_DEPENDS "${source}/*")

    add_custom_command(
        OUTPUT "${output}/Assets.car" "${output}/${icon}.icns"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${output}"
        COMMAND xcrun actool "${source}"
                --compile "${output}"
                --output-format human-readable-text --notices --warnings --errors
                --output-partial-info-plist "${output}/partial.plist"
                --app-icon ${icon} --include-all-app-icons
                --enable-on-demand-resources NO
                --development-region en --target-device mac --platform macosx
                --minimum-deployment-target "${deployment}"
        DEPENDS ${icon_files}
        COMMENT "Compiling the ${icon} app icon"
        VERBATIM)

    set_source_files_properties(
        "${output}/Assets.car" "${output}/${icon}.icns"
        PROPERTIES GENERATED TRUE MACOSX_PACKAGE_LOCATION "Resources")

    target_sources(${target} PRIVATE "${output}/Assets.car" "${output}/${icon}.icns")
    set_target_properties(${target} PROPERTIES MACOSX_BUNDLE_ICON_FILE ${icon})

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND chmod u+w "$<TARGET_BUNDLE_DIR:${target}>/Contents/Info.plist"
        COMMAND plutil -replace CFBundleIconName -string ${icon}
                "$<TARGET_BUNDLE_DIR:${target}>/Contents/Info.plist"
        VERBATIM)

endfunction()

# MSVC options shared by all apps. The emulators also inherit the options of
# rvlib and the cores, which treat warnings as errors. Hence, the list has to
# disable all warnings that are caused by Qt or by platform checks.
set(SI_MSVC_OPTIONS
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
        # $<$<CXX_COMPILER_ID:MSVC>:/WX>
        $<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4100>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4172>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4201>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4324>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4458>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4702>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4805>
        $<$<CXX_COMPILER_ID:MSVC>:/wd4996>)


#
# Silicium
#

qt_add_executable(silicium
        MACOSX_BUNDLE
        "Silicium/main.cpp")

# Silicium carries a plist of its own because it is the app that declares the
# .rvm document type; the emulators stay on Qt's stock template.
set_target_properties(silicium PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Apps/bin"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Silicium/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "Silicium"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${SI_BUNDLE_PREFIX}.silicium"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${SI_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${SI_BUILD_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "${SI_COPYRIGHT}")

# The bundle is called Silicium.app (the target keeps its lower-case name)
if(APPLE)
    set_target_properties(silicium PROPERTIES OUTPUT_NAME "Silicium")
endif()

si_app_icon(silicium Si)

# The binary dir carries the generated version.h, which config.h includes.
target_include_directories(silicium PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR})

# The Hub doesn't link the emulator cores, but uses a header that doesn't
# depend on the rest of VCCore (VCCore/Media/ProgramCartridge.h).
target_include_directories(silicium PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../Cores")

target_link_libraries(silicium PRIVATE
        Sulfur
        Sulfurplugin
        utlib
        rvlib
        Qt6::Core
        Qt6::Concurrent
        Qt6::Graphs     # Only used in QML, but macdeployqt would miss it otherwise
        Qt6::Gui
        Qt6::Multimedia
        Qt6::Network
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickDialogs2
        Qt6::QuickEffects
        SDL3::SDL3
        rilib)

# Compiler options
target_compile_options(silicium PRIVATE

        # MSVC
        ${SI_MSVC_OPTIONS}

        # GCC
        $<$<CXX_COMPILER_ID:GNU>:-Wall>
        $<$<CXX_COMPILER_ID:GNU>:-Werror>
        $<$<CXX_COMPILER_ID:GNU>:-Wno-restrict>
        $<$<CXX_COMPILER_ID:GNU>:-Wno-unused-parameter>
        $<$<CXX_COMPILER_ID:GNU>:-Wno-attributes>
        $<$<CXX_COMPILER_ID:GNU>:-fconcepts>

        # Clang / AppleClang
        $<$<CXX_COMPILER_ID:Clang>:-Wall>
        $<$<CXX_COMPILER_ID:Clang>:-Werror>
        $<$<CXX_COMPILER_ID:Clang>:-Wno-unused-parameter>
        $<$<CXX_COMPILER_ID:Clang>:-Wno-gnu-anonymous-struct>
        $<$<CXX_COMPILER_ID:Clang>:-Wno-nested-anon-types>
        $<$<CXX_COMPILER_ID:AppleClang>:-Wall>
        $<$<CXX_COMPILER_ID:AppleClang>:-Werror>
        $<$<CXX_COMPILER_ID:AppleClang>:-Wno-unused-parameter>
        $<$<CXX_COMPILER_ID:AppleClang>:-Wno-gnu-anonymous-struct>
        $<$<CXX_COMPILER_ID:AppleClang>:-Wno-nested-anon-types>
)

# The content of the top-level Assets folder is embedded into the apps (icons,
# images, Roms, markdown, ...). A file is added to all apps unless it is listed
# below. To make a listed file available in another app, add it to that app's list,
# too. The lists only contain large files, because small ones aren't worth it.

# Only used by the Hub. The Roms are the ones it copies into new Amiga machines
# (see MachineFactory::createAmigaWorkspace).
set(SI_ASSETS_silicium
        backgrounds/preferences-bg.png
        images/amiga-logo.png
        images/amiga-engine.png
        images/atari-engine.png
        images/c64-engine.png
        images/logo.png
        images/monitor.png
        images/overlay-amiga.png
        images/overlay-atari.png
        images/overlay-c64.png
        images/si-icon.png
        Roms/aros-20260820-ext.bin
        Roms/aros-20260820-rom.bin
        Roms/diagrom-13.bin
        Roms/kickslopstart-00-02-72.rom)

set(SI_ASSETS_SiC64
        icons/app-vc.png
        images/c64-engine.png
        images/c64-model-1.png
        images/c64-model-2.png
        images/c64-model-3.png
        images/media-525-dd-cbm.png)

# SiAmiga offers all Roms
file(GLOB SI_ASSETS_SiAmiga RELATIVE "${SI_ASSETS_DIR}" CONFIGURE_DEPENDS "${SI_ASSETS_DIR}/Roms/*")
list(APPEND SI_ASSETS_SiAmiga
        icons/app-va.png
        images/amiga-engine.png
        images/media-35-dd-amiga.png
        images/media-35-hd-amiga.png
        images/media-fs-amiga.png
        images/monitor.png
        images/overlay-amiga.png)

set(SI_ASSETS_Si2600
        icons/app-tiara.png
        images/atari-engine.png
        images/atari-console.png
        images/atari-joystick.png
        images/cart-2600.jpg)

# Embeds the assets into an app. A file such as Assets/images/foo.png becomes
# :/images/foo.png. The Icon Composer files are left out, because they are only
# used to build the app icons. .DS_Store is Finder litter.
function(si_add_assets target)

    file(GLOB_RECURSE files RELATIVE "${SI_ASSETS_DIR}" CONFIGURE_DEPENDS "${SI_ASSETS_DIR}/*")
    list(FILTER files EXCLUDE REGEX "(^|/)\\.DS_Store$")
    list(FILTER files EXCLUDE REGEX "\\.icon/")

    # Drop the files of the other apps
    list(REMOVE_ITEM files
            ${SI_ASSETS_silicium} ${SI_ASSETS_SiC64} ${SI_ASSETS_SiAmiga} ${SI_ASSETS_Si2600})
    list(APPEND files ${SI_ASSETS_${target}})
    list(TRANSFORM files PREPEND "${SI_ASSETS_DIR}/")

    # The name has to be unique, because Qt names the generated files after it
    qt_add_resources(${target} "assets_files_${target}"
            PREFIX "/"
            BASE "${SI_ASSETS_DIR}"
            FILES ${files})
endfunction()

si_add_assets(silicium)

# The showcase virtual machines are Silicium (Hub) content only -- SiC64 has no
# use for them -- so they live under Silicium/ rather than Assets. Only those in
# the Bundled folder become a part of the app (see Silicium/Showcases/README.md).
# PREFIX and BASE map them to :/Showcases/..., which is what
# HubController::setupShowcases() reads.
# Finder litter would otherwise be embedded in the binary and extracted into
# the showcase folder at runtime (see the same filter above).
file(GLOB_RECURSE SHOWCASE_RESOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Silicium/Showcases/Bundled/*")
list(FILTER SHOWCASE_RESOURCES EXCLUDE REGEX "/\\.DS_Store$")

qt_add_resources(silicium "showcase_files"
        PREFIX "/Showcases"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/Silicium/Showcases/Bundled"
        FILES ${SHOWCASE_RESOURCES})

file(GLOB_RECURSE SILICIUM_QML_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Silicium/*.qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/Shared/*.qml")
list(TRANSFORM SILICIUM_QML_SOURCES REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "")

qt_add_qml_module(silicium
        URI siliciumUI
        VERSION 1.0
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/silicium/siliciumUI"
        QML_FILES ${SILICIUM_QML_SOURCES})

#
# SiC64
#

qt_add_executable(SiC64
        MACOSX_BUNDLE
        "SiC64/main.cpp")

# The target name matches this source subdirectory's name, which would
# otherwise collide with the build-tree mirror CMake creates for it. Give
# the binary its own output directory to avoid that clash.
set_target_properties(SiC64 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Apps/bin"
        MACOSX_BUNDLE_BUNDLE_NAME "SiC64"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${SI_BUNDLE_PREFIX}.SiC64"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${SI_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${SI_BUILD_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "${SI_COPYRIGHT}")

si_app_icon(SiC64 SiC64)

# The binary dir carries the generated version.h, which config.h includes.
target_include_directories(SiC64 PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR})

target_compile_options(SiC64 PRIVATE ${SI_MSVC_OPTIONS})

target_link_libraries(SiC64 PRIVATE
        Sulfur
        Sulfurplugin
        utlib
        rvlib
        VCCore
        shaderlib
        Qt6::Core
        Qt6::Concurrent
        Qt6::Gui
        Qt6::Multimedia
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickDialogs2
        Qt6::QuickEffects
        SDL3::SDL3
        rilib)

si_add_assets(SiC64)

file(GLOB_RECURSE SIC64_QML_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/SiC64/*.qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/Shared/*.qml")
list(TRANSFORM SIC64_QML_SOURCES REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "")

# SiC64's module must use a different URI from silicium's. Two QML modules that
# declare the same URI in the same CMake configuration clash during type
# registration -- the app nondeterministically fails to resolve some of its own
# types ("X is not a type"). The two apps were kept apart by living in separate
# directory scopes before; now that both modules are defined here, they need
# distinct URIs. This changes SiC64's resource prefix to qrc:/qt/qml/sic64UI/...
# (see SiC64/main.cpp). Shared QML types still resolve for both apps via the
# implicit same-module import, so no shared .qml needs an explicit module import.
qt_add_qml_module(SiC64
        URI sic64UI
        VERSION 1.0
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/SiC64/sic64UI"
        QML_FILES ${SIC64_QML_SOURCES})

#
# SiAmiga
#
# Stub only: proves VACore links and runs inside a standalone app, and that
# the build chain accommodates a third executable alongside silicium and
# SiC64. The real Amiga backend (an equivalent of SiC64Controller and friends)
# is built out in a later step, once the Amiga UI work begins in earnest.
qt_add_executable(SiAmiga
        MACOSX_BUNDLE
        "SiAmiga/main.cpp")

# The target name matches this source subdirectory's name, which would
# otherwise collide with the build-tree mirror CMake creates for it. Give
# the binary its own output directory to avoid that clash.
set_target_properties(SiAmiga PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Apps/bin"
        MACOSX_BUNDLE_BUNDLE_NAME "SiAmiga"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${SI_BUNDLE_PREFIX}.SiAmiga"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${SI_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${SI_BUILD_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "${SI_COPYRIGHT}")

si_app_icon(SiAmiga SiAm)

# The binary dir carries the generated version.h, which config.h includes.
target_include_directories(SiAmiga PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR})

target_compile_options(SiAmiga PRIVATE ${SI_MSVC_OPTIONS})

target_link_libraries(SiAmiga PRIVATE
        Sulfur
        Sulfurplugin
        shaderlib
        utlib
        rvlib
        VACore
        Qt6::Core
        Qt6::Concurrent
        Qt6::Gui
        Qt6::Multimedia
        Qt6::Quick
        Qt6::QuickControls2
        SDL3::SDL3
        rilib)

# The interlace merge shader (see SiAmMergeNode). qsb compiles the GLSL once
# and packs a SPIR-V/MSL/HLSL/GLSL variant for every RHI backend into the
# .qsb, which is what makes one shader source work across platforms.
#
# BATCHABLE is required for anything drawn through a QSGMaterialShader: the
# scene graph batches geometry and draws it with a rewritten vertex shader
# carrying an extra attribute. Without that variant in the bundle the
# renderer looks for the attribute, doesn't find it, and hands the backend
# an attribute index of -1.
#
# The two newer GLSL versions are the ones of shaderlib, which combines the
# fragment shader with its own vertex shader. Both need to be the same version.
qt_add_shaders(SiAmiga "siamiga_shaders"
        BATCHABLE
        PREFIX "/shaders"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/SiAmiga/Shaders"
        GLSL "100es,120,150,300es,330"
        FILES
        "SiAmiga/Shaders/merge.vert"
        "SiAmiga/Shaders/merge.frag")

# The merge shader of SiC64 (see the comment above SiAmiga's shaders)
qt_add_shaders(SiC64 "sic64_shaders"
        BATCHABLE
        PREFIX "/shaders"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/SiC64/Shaders"
        GLSL "100es,120,150,300es,330"
        FILES
        "SiC64/Shaders/sic64merge.vert"
        "SiC64/Shaders/sic64merge.frag")

si_add_assets(SiAmiga)

file(GLOB_RECURSE SIAMIGA_QML_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/SiAmiga/*.qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/Shared/*.qml")
list(TRANSFORM SIAMIGA_QML_SOURCES REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "")

# The config window pulls in the shared chrome components (SettingsPage,
# ConfigToolbar, ...), so Shared/*.qml joins the module now -- see main.cpp
# for the Assets/Preferences/Theme singletons those components need.
#
# SiAmiga's module needs its own URI, for the same reason SiC64's does (see
# the comment above qt_add_qml_module(SiC64, ...)).
qt_add_qml_module(SiAmiga
        URI siamigaUI
        VERSION 1.0
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/SiAmiga/siamigaUI"
        QML_FILES ${SIAMIGA_QML_SOURCES})

#
# Si2600
#

qt_add_executable(Si2600
        MACOSX_BUNDLE
        "Si2600/main.cpp")

# The target name matches this source subdirectory's name, which would
# otherwise collide with the build-tree mirror CMake creates for it. Give
# the binary its own output directory to avoid that clash.
set_target_properties(Si2600 PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Apps/bin"
        MACOSX_BUNDLE_BUNDLE_NAME "Si2600"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${SI_BUNDLE_PREFIX}.Si2600"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${SI_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${SI_BUILD_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "${SI_COPYRIGHT}")

si_app_icon(Si2600 Si2600)

# The binary dir carries the generated version.h, which config.h includes.
target_include_directories(Si2600 PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR})

target_compile_options(Si2600 PRIVATE ${SI_MSVC_OPTIONS})

target_link_libraries(Si2600 PRIVATE
        Sulfur
        Sulfurplugin
        utlib
        rvlib
        TICore
        shaderlib
        Qt6::Core
        Qt6::Concurrent
        Qt6::Gui
        Qt6::Multimedia
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickDialogs2
        Qt6::QuickEffects
        SDL3::SDL3
        rilib)

# The merge shader of Si2600 (see the comment above SiAmiga's shaders)
qt_add_shaders(Si2600 "si2600_shaders"
        BATCHABLE
        PREFIX "/shaders"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/Si2600/Shaders"
        GLSL "100es,120,150,300es,330"
        FILES
        "Si2600/Shaders/si2600merge.vert"
        "Si2600/Shaders/si2600merge.frag")

si_add_assets(Si2600)

file(GLOB_RECURSE SI2600_QML_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Si2600/*.qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/Shared/*.qml")
list(TRANSFORM SI2600_QML_SOURCES REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "")

# The module needs its own URI, for the same reason SiC64's does (see the comment
# above qt_add_qml_module(SiC64, ...)).
qt_add_qml_module(Si2600
        URI si2600UI
        VERSION 1.0
        OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Si2600/si2600UI"
        QML_FILES ${SI2600_QML_SOURCES})

#
# Subdirectories
#

add_subdirectory(Silicium)
add_subdirectory(SiC64)
add_subdirectory(SiAmiga)
add_subdirectory(Si2600)
add_subdirectory(Shared)

#
# Dependencies
#

# The Hub launches the emulators and exchanges data with them. Building the Hub
# therefore builds them, too. Otherwise, it might launch outdated versions.
add_dependencies(silicium SiC64 SiAmiga Si2600)

target_sources(silicium PRIVATE debug.cpp)
