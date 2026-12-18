target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

Console.cpp
RetroShell.cpp
RSCommand.cpp
RSError.cpp
TextStorage.cpp

)
