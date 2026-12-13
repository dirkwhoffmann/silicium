target_include_directories(silicium PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(SiC64 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(SiAmiga PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(Si2600 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(silicium PRIVATE
        AudioController.cpp)

target_sources(SiC64 PRIVATE
        AudioController.cpp)

target_sources(SiAmiga PRIVATE
        AudioController.cpp)
target_sources(Si2600 PRIVATE
        AudioController.cpp)
