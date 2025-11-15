set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(oasc_host_console
    src/main.cpp
    src/ui/MainWindow.cpp
    src/core/TelemetryClient.cpp
    src/core/TelemetryDispatcher.cpp
)

target_include_directories(oasc_host_console
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(oasc_host_console
    PRIVATE
        Qt6::Widgets
        Qt6::Network
        oasc_comms
)

target_compile_features(oasc_host_console PRIVATE cxx_std_20)
