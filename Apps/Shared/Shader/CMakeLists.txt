# Connects shaderlib with the GUI. Only added to apps that support shaders.
target_include_directories(SiAmiga PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(SiAmiga PRIVATE ShaderModel.cpp)
