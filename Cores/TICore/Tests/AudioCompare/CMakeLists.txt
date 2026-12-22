# Records the audio output of the core. It is only built on request.
add_executable(TiaraAudioCompare EXCLUDE_FROM_ALL AudioCompare.cpp)
target_link_libraries(TiaraAudioCompare TICore utlib rvlib)

# The tool steps the emulator by hand, which needs access to its internals
if(NOT MSVC)
  target_compile_options(TiaraAudioCompare PRIVATE -fno-access-control)
endif()
