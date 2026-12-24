target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

Configurable.cpp
ConfigurableComponent.cpp
CoreError.cpp
Defaults.cpp
DefaultsTable.cpp
Dumpable.cpp
Emulator.cpp
Host.cpp
Option.cpp
SubComponent.cpp

)
