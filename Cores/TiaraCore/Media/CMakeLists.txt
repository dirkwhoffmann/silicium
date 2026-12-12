target_include_directories(TiaraCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TiaraCore PRIVATE

AnyFile.cpp
MediaError.cpp
Snapshot.cpp

)

add_subdirectory(Cartridges)
