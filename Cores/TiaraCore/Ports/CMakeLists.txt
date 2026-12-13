target_include_directories(TiaraCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TiaraCore PRIVATE

AudioPort.cpp
AudioStream.cpp
CartPort.cpp
ControlPort.cpp
ControlPortBase.cpp
VideoPort.cpp

)
