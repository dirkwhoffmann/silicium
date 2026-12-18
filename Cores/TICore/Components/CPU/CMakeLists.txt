target_include_directories(TICore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TICore PRIVATE

CPU.cpp
CPUBase.cpp

)

add_subdirectory(Peddle)
