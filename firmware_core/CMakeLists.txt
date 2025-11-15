add_library(oasc_firmware_core
    src/SignalFilters.cpp
    src/SensorSimulator.cpp
    src/UdpPublisher.cpp
)

target_include_directories(oasc_firmware_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(oasc_firmware_core PUBLIC cxx_std_20)

target_link_libraries(oasc_firmware_core
    PUBLIC
        oasc_comms
)

add_executable(sensor_head_sim
    src/SimulatorMain.cpp
)

target_link_libraries(sensor_head_sim
    PRIVATE
        oasc_firmware_core
        oasc_comms
)
