# Self-test of the core
add_executable(TiaraSelfTest SelfTest/SelfTest.cpp)
target_link_libraries(TiaraSelfTest TICore utlib rvlib)
add_test(NAME TiaraSelfTest COMMAND TiaraSelfTest)

# Reference emulator (third-party code, only used by the comparison test)
file(GLOB JIGO_SOURCES ThirdParty/Jigo2600/*.cpp)
add_library(Jigo2600 STATIC EXCLUDE_FROM_ALL ${JIGO_SOURCES} Compare/JigoMachine.cpp)
set_target_properties(Jigo2600 PROPERTIES CXX_STANDARD 17) # json.hpp does not support C++20
target_include_directories(Jigo2600 PUBLIC ThirdParty/Jigo2600)
target_compile_definitions(Jigo2600 PRIVATE JIGO_COLOR_NUMBERS)
if(NOT MSVC)
  target_compile_options(Jigo2600 PRIVATE -w)
endif()

# Comparison test. It is only built on request, because the games are not part
# of the repository
add_executable(TiaraCompare EXCLUDE_FROM_ALL Compare/Compare.cpp Compare/TiaraMachine.cpp)
target_link_libraries(TiaraCompare TICore Jigo2600 utlib rvlib)

add_subdirectory(AudioCompare)
