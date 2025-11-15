include(FetchContent)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

FetchContent_MakeAvailable(googletest)

add_executable(oasc_test_suite
    test_protocol.cpp
    test_filters.cpp
)

target_link_libraries(oasc_test_suite
    PRIVATE
        oasc_comms
        oasc_firmware_core
        GTest::gtest_main
)

add_test(NAME oasc_tests COMMAND oasc_test_suite)
