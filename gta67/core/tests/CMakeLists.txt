add_executable(test_core
  main_core.cpp
  test_audio.cpp
  test_math.cpp
  test_config.cpp
  test_event.cpp
  test_entity.cpp
  test_clock.cpp
  test_module.cpp
  test_log.cpp
  test_keygen.cpp
  test_gxt.cpp
)
target_link_libraries(test_core PRIVATE gta67_core)
add_test(NAME core COMMAND test_core)

add_executable(test_platform
  main_core.cpp
  test_audio_sink.cpp
  test_platform.cpp
  test_res.cpp
  test_gfx.cpp
  test_world.cpp
  test_phys.cpp
  test_ai.cpp
  test_game.cpp
  test_ui.cpp
  test_perf.cpp
)
target_link_libraries(test_platform PRIVATE gta67_core gta67_platform_hoststub)
target_compile_definitions(test_platform PRIVATE
  "GTA67_TEST_ASSETS=\"${CMAKE_SOURCE_DIR}/assets_test\"")
add_test(NAME platform_hoststub COMMAND test_platform)
