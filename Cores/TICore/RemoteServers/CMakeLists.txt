target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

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
