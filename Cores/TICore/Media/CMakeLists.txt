target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

AnyFile.cpp
MediaError.cpp
Snapshot.cpp

)

add_subdirectory(Cartridges)
