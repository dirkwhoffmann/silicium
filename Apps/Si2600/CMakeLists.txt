target_include_directories(Si2600 PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/Chrome
        ${CMAKE_CURRENT_SOURCE_DIR}/Config
        ${CMAKE_CURRENT_SOURCE_DIR}/Inspector)

target_sources(Si2600 PRIVATE
        Si2600Controller.cpp
        Si2600MediaController.cpp
        Si2600MergeNode.cpp
        Si2600Renderer.cpp
        Si2600InfoController.cpp
        Si2600ActivityController.cpp
        Config/Si2600ConfigController.cpp
        Inspector/Si2600InspectorController.cpp
        Inspector/Audio/Si2600AudioController.cpp
        Inspector/Audio/Si2600Waveform.cpp
        Inspector/CPU/Si2600CPUController.cpp
        Inspector/CPU/Si2600InstructionModel.cpp
        Inspector/CPU/Si2600TraceModel.cpp
        Inspector/Events/Si2600EventController.cpp
        Inspector/Events/Si2600EventTableModel.cpp
        Inspector/LogicAnalyzer/Si2600LogicAnalyzerController.cpp
        Inspector/LogicAnalyzer/Si2600LogicView.cpp
        Inspector/Memory/Si2600MemoryController.cpp
        Inspector/Memory/Si2600MemDumpModel.cpp
        Inspector/PIA/Si2600PIAController.cpp
        Inspector/TIA/Si2600TIAController.cpp
        Inspector/TIA/Si2600TIARegController.cpp
        Inspector/XRay/Si2600XRayController.h
        Inspector/XRay/Si2600XRayView.cpp)
