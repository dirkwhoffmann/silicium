target_include_directories(silicium PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(SiC64 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(SiAmiga PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(Si2600 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB CPP_FILES CONFIGURE_DEPENDS  "*.cpp")
list(TRANSFORM CPP_FILES REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "")

target_sources(silicium PRIVATE
        ${CPP_FILES}
)
target_sources(SiC64 PRIVATE
        ${CPP_FILES}
)
target_sources(SiAmiga PRIVATE
        ${CPP_FILES}
)
target_sources(Si2600 PRIVATE
        ${CPP_FILES}
)

# SleepGuard.cpp talks to IOKit on macOS
# MachineFactory uses a header that doesn't depend on the rest of VCCore
# (VCCore/Media/ProgramCartridge.h)
target_include_directories(SiC64 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Cores")
target_include_directories(SiAmiga PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Cores")
target_include_directories(Si2600 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Cores")

if (APPLE)
    target_link_libraries(silicium PRIVATE "-framework IOKit")
    target_link_libraries(SiC64 PRIVATE "-framework IOKit")
    target_link_libraries(SiAmiga PRIVATE "-framework IOKit")
    target_link_libraries(Si2600 PRIVATE "-framework IOKit")
endif()

add_subdirectory(Audio)
add_subdirectory(Input)
add_subdirectory(Logger)
add_subdirectory(Preferences)
add_subdirectory(QML)
add_subdirectory(rilib)
add_subdirectory(Shader)
add_subdirectory(Video)
