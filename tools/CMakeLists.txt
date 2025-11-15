add_executable(oasc_recorder
    recorder/main.cpp
)

target_link_libraries(oasc_recorder
    PRIVATE
        oasc_comms
)

target_compile_features(oasc_recorder PRIVATE cxx_std_20)

add_executable(oasc_player
    player/main.cpp
)

target_link_libraries(oasc_player
    PRIVATE
        oasc_comms
)

target_compile_features(oasc_player PRIVATE cxx_std_20)
