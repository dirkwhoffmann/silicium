# shaderlib
#
# The video effects of the emulators, ported from RetroVisor. A picture goes in,
# a picture comes out. In between, it is resampled, run through a shader, and
# optionally compared with the original (texture debugger).
#
# The one rule: shaderlib knows nothing about the emulators. An application
# hands over a texture, the visible part of it, and the settings.
#
# Everything is drawn with QRhi, Qt's graphics layer, and nothing but fragment
# shaders. This makes one source work on Metal, Vulkan, Direct3D, and OpenGL.
# QRhi comes with a limited compatibility promise, which is why it belongs to
# Qt's private modules. All uses are kept in this library and in the scene graph
# nodes of the applications.
#
# Layout:
#
#     src/      Settings       what can be configured, and the current values
#               Pass           draws a texture with a fragment shader
#               Resampler      bilinear and Lanczos scaling
#               Filters        blur, dilation, and Gauss pyramid
#               Debugger       shows the original next to the effect
#               Shader         base class of all shaders
#               ShaderLibrary  the list of available shaders
#               Sankara        composite video and cathode ray tube
#               CrtEasy        a simple cathode ray tube
#               ColorFilter    monochrome monitors and blur
#               ColorSplitter  shows or replaces single color channels
#               ShaderChain    resampler, shader, and debugger in a row
#               SceneTexture   passes the result to the scene graph of Qt Quick
#     shaders/  the GLSL sources, available as :/shaderlib/<name>.qsb
#     Tests/    shaderlibtest (not built by default)

# The use of the private module is intended
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 COMPONENTS GuiPrivate REQUIRED)

file(GLOB SHADERLIB_SOURCES CONFIGURE_DEPENDS "src/*.cpp" "src/*.h")
file(GLOB SHADERLIB_SHADERS CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "shaders/*.vert" "shaders/*.frag")

qt_add_library(shaderlib STATIC ${SHADERLIB_SOURCES})
target_include_directories(shaderlib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(shaderlib PUBLIC Qt6::Gui Qt6::GuiPrivate)

# The shaders need features that are missing in the oldest GLSL versions, which
# qsb generates by default (e.g. textureSize)
qt_add_shaders(shaderlib "shaderlib_shaders"
        PREFIX "/shaderlib"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        GLSL "300es,330"
        FILES ${SHADERLIB_SHADERS})

qt_add_executable(shaderlibtest EXCLUDE_FROM_ALL Tests/main.cpp)
target_link_libraries(shaderlibtest PRIVATE shaderlib)
