target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

Atari.cpp
AtariBase.cpp

)

add_subdirectory(CPU)
add_subdirectory(Memory)
add_subdirectory(PIA)
add_subdirectory(TIA)
