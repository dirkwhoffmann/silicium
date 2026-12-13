target_include_directories(TiaraCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TiaraCore PRIVATE

RpcServer.cpp
StdioTransport.cpp

)
