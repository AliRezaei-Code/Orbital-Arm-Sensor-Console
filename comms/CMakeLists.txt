add_library(oasc_comms
    src/Protocol.cpp
    src/TelemetryMessages.cpp
)

target_include_directories(oasc_comms
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(oasc_comms PUBLIC cxx_std_20)

set_target_properties(oasc_comms PROPERTIES OUTPUT_NAME oasc_comms)
