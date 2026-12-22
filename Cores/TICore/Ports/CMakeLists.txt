target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

AudioPort.cpp
AudioPortBase.cpp
AudioStream.cpp
CartPort.cpp
ControlPort.cpp
ControlPortBase.cpp
VideoPort.cpp

)
