# Existing title-specific development cases; engine BUILD_TESTING opts in.
set(S1_GAME "${CMAKE_CURRENT_LIST_DIR}/../game")
set(S1_GENERATED_SOUND "${CMAKE_BINARY_DIR}/clone-input/sonic")
get_target_property(S1_CLONE_PROGRAM_DIR SonicTheHedgehogRecomp GENESIS_CLONE_PROGRAM_DIR)

option(SONIC1_SOUND_DRIVER_TESTS "Build retained sound adapter and ROM conversion cases" OFF)
if(SONIC1_SOUND_DRIVER_TESTS)
    if(NOT S1_CLONE_PROGRAM_DIR OR S1_CLONE_PROGRAM_DIR STREQUAL "S1_CLONE_PROGRAM_DIR-NOTFOUND")
        message(FATAL_ERROR "Sound adapter cases require the shared sound program")
    endif()
    add_executable(sonic1_sound_assets_test sound_assets_test.c
        "${S1_GAME}/sonic1_sound_assets.c" "${CMAKE_SOURCE_DIR}/recomp-ui/src/common/sha256.c")
    target_include_directories(sonic1_sound_assets_test PRIVATE
        "${S1_GAME}" "${CMAKE_SOURCE_DIR}/recomp-ui/src/common")
    foreach(_sound_target sonic1_sound_driver_test sonic1_sound_driver_plain_test)
        add_executable(${_sound_target} sound_driver_test.c
            "${S1_GAME}/sonic1_sound_driver.c" "${S1_GAME}/sonic1_sound_mods.c"
            "${S1_GAME}/sonic1_sound_assets.c" "${S1_GAME}/sonic1_debug.c"
            "${RUNNER_ROOT}/sound/clone_driver_runtime.c"
            "${RUNNER_ROOT}/host_atomic_file.c" "${RUNNER_ROOT}/mod_transaction.c"
            "${CMAKE_SOURCE_DIR}/recomp-ui/src/common/sha256.c")
        target_include_directories(${_sound_target} PRIVATE "${S1_GAME}" "${S1_GENERATED_SOUND}"
            "${RECOMP_ROOT}/components"
            "${RUNNER_ROOT}" "${RUNNER_ROOT}/include" "${RUNNER_ROOT}/video"
            "${RUNNER_ROOT}/external/superzazu" "${RUNNER_ROOT}/external/clowncommon"
            "${CMAKE_SOURCE_DIR}/recomp-ui/src" "${CMAKE_SOURCE_DIR}/recomp-ui/src/common"
            ${SDL2_PARENT_INCLUDE_DIRS})
        target_compile_definitions(${_sound_target} PRIVATE RECOMP_LAUNCHER=1 SDL_MAIN_HANDLED=1)
        target_link_libraries(${_sound_target} PRIVATE SDL2::SDL2
            recomp-mod-core::core recomp-persistence-core::core)
    endforeach()
    target_compile_definitions(sonic1_sound_driver_test PRIVATE SONIC1_CLONE_DRIVER=1)
endif()

add_executable(sonic1_game_video_test runtime/sonic1_video_test.c
    "${S1_GAME}/sonic1_video.c" "${S1_GAME}/sonic1_audio.c")
target_compile_definitions(sonic1_game_video_test PRIVATE S1_VIDEO_VERIFY=1)
target_include_directories(sonic1_game_video_test PRIVATE
    "${RUNNER_ROOT}" "${RUNNER_ROOT}/include" "${RECOMP_ROOT}/components" "${S1_GAME}")
add_test(NAME sonic1_game_video COMMAND sonic1_game_video_test)
