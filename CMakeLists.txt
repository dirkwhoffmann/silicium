cmake_minimum_required(VERSION 3.20)

# The oldest macOS version the apps run on. It must not be lower than what the
# bundled Homebrew libraries need (Tools/deploy-macos.sh checks this). The CI
# passes a lower value, because its machines run older versions of macOS.
if(NOT DEFINED SILICIUM_MACOS_VERSION)
    set(SILICIUM_MACOS_VERSION "27.2")
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "${SILICIUM_MACOS_VERSION}")

project(silicium)

set(CMAKE_CXX_STANDARD 20)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# The cores (emulators) do not depend on Qt or SDL. Turning this option off
# builds only them, which is what the CI does for its quick core jobs.
option(SILICIUM_BUILD_APPS "Build the Qt apps (Hub, SiC64, SiAmiga)" ON)

if(SILICIUM_BUILD_APPS)

    find_package(SDL3 REQUIRED CONFIG)

    find_package(Qt6 COMPONENTS
            Core
            Concurrent
            Graphs
            Gui
            Multimedia
            Network
            Quick
            QuickControls2
            QuickDialogs2
            QuickEffects
            ShaderTools
            REQUIRED)

    qt_standard_project_setup()
    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)

    add_subdirectory(Sulfur)
    add_subdirectory(shaderlib)
    add_subdirectory(Apps)
endif()

add_subdirectory(Cores)
