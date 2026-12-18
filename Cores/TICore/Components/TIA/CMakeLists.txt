target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

BeamTraps.cpp
Texture.cpp
TIA.cpp
TIABase.cpp

)

add_subdirectory(XRay)
