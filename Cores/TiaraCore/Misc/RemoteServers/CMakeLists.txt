target_include_directories(TiaraCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TiaraCore PRIVATE

RemoteManager.cpp
RemoteServer.cpp
RshServer.cpp
McpServer.cpp
RpcServer.cpp
PromServer.cpp
Socket.cpp
Transport.cpp
StdioTransport.cpp
TcpTransport.cpp
HttpTransport.cpp
)
