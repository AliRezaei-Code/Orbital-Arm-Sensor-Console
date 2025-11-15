cmake_minimum_required(VERSION 3.20)

project(OrbitalArmSensorConsole VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OASC_BUILD_HOST_CONSOLE "Build the Qt host operator console" OFF)
option(OASC_BUILD_TOOLS "Build CLI utilities" ON)
option(OASC_ENABLE_TESTS "Build unit tests" ON)
option(OASC_ENABLE_EMBEDDED_MODE "Enable constraints mimicking embedded builds" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

add_subdirectory(comms)
add_subdirectory(firmware_core)

if(OASC_BUILD_HOST_CONSOLE)
    add_subdirectory(host_console)
endif()

if(OASC_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(OASC_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# firmware_core, host_console, and tools targets will be added in subsequent steps.
