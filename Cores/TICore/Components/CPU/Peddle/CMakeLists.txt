target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

Peddle.cpp
PeddleDebugger.cpp
PeddleDisassembler.cpp
StrWriter.cpp
SymbolTable.cpp

)
