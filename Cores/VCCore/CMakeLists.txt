cmake_minimum_required(VERSION 3.20 FATAL_ERROR)

# Set the project name
project(VCCore)

# Enable testing
enable_testing()

# Specify the C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS False)

# Set the optimization level (if not specified on the command line)
if(NOT CMAKE_BUILD_TYPE)
set(CMAKE_BUILD_TYPE Release)
endif()

# Find and optionally link zlib
find_package(ZLIB QUIET)
if(ZLIB_FOUND)
  message(STATUS "Found ZLIB: ${ZLIB_LIBRARIES}")
else()
  message(STATUS "ZLIB not found. Compression support will be disabled.")
endif()

# Add the emulator library
add_library(VCCore VirtualC64.cpp vcdebug.cpp)

# Add the headless app
add_executable(VC64Headless Headless.cpp vcdebug.cpp)
target_link_libraries(VC64Headless
        VCCore
        utlib
        rvlib)

# Specify compile options
target_compile_definitions(VCCore PRIVATE _USE_MATH_DEFINES)
if(WIN32)
  target_link_libraries(VC64Headless ws2_32)
endif()
if(MSVC)
  target_compile_options(VCCore PRIVATE /W4 /WX /Zc:preprocessor)
  target_compile_options(VCCore PRIVATE /wd4100 /wd4201 /wd4324 /wd4458 /wd4996)
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(VCCore PRIVATE -Wall -Werror)
  target_compile_options(VCCore PRIVATE -Wno-restrict)
  target_compile_options(VCCore PRIVATE -Wno-unused-parameter)
  target_compile_options(VCCore PRIVATE -Wno-attributes)
  target_compile_options(VCCore PRIVATE -fconcepts)
else()
  target_compile_options(VCCore PRIVATE -Wall -Werror)
  target_compile_options(VCCore PRIVATE -Wno-unused-parameter)
  target_compile_options(VCCore PRIVATE -Wno-gnu-anonymous-struct)
  target_compile_options(VCCore PRIVATE -Wno-nested-anon-types)
endif()

# Add include paths
if(TARGET silicium)
  target_include_directories(silicium PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
endif()
target_include_directories(VCCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Core framework
include(${CMAKE_CURRENT_SOURCE_DIR}/../corelib/corelib.cmake)
add_corelib(VCCore)

# Subdirectories
add_subdirectory(Infrastructure)
add_subdirectory(Components)
add_subdirectory(Ports)
add_subdirectory(Media)
add_subdirectory(Misc)
add_subdirectory(Peripherals)
add_subdirectory(RemoteServers)
add_subdirectory(RetroShell)

# Threads
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# Link external libs
target_link_libraries(VCCore
        CoresInterface
        utlib
        rvlib
        resid Threads::Threads)

# target_link_libraries(VCCore lz4)
# target_link_libraries(VC64Headless lz4)

# Link ZLIB if available
if(ZLIB_FOUND)
  target_link_libraries(VCCore ZLIB::ZLIB)
  target_link_libraries(VC64Headless ZLIB::ZLIB)
  target_compile_definitions(VCCore PUBLIC USE_ZLIB=1)  # Optional define for conditional compilation
endif()

# Add tests
# add_test(NAME SelfTest1 COMMAND VC64Headless --verbose --footprint)
# add_test(NAME SelfTest2 COMMAND VC64Headless --verbose --smoke)
# add_test(NAME SelfTest3 COMMAND VC64Headless --verbose --diagnose)
