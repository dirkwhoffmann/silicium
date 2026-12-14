target_include_directories(TiaraCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TiaraCore PRIVATE

BeamTraps.cpp
Texture.cpp
TIA.cpp
TIABase.cpp

)

add_subdirectory(XRay)
