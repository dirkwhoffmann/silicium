target_include_directories(TiaraCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(TiaraCore PRIVATE

CPU.cpp
CPUBase.cpp

)

add_subdirectory(Peddle)
