# Connects shaderlib with the GUI
foreach(app SiC64 SiAmiga Si2600)
    target_include_directories(${app} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
    target_sources(${app} PRIVATE PictureNode.cpp ShaderModel.cpp)
endforeach()
