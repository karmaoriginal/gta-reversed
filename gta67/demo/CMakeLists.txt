# Demo headless F11 (host): integración end-to-end verificada por ctest.
add_executable(gta67_demo main.cpp)
target_link_libraries(gta67_demo PRIVATE gta67_core gta67_platform_hoststub)
target_compile_definitions(gta67_demo PRIVATE
  "GTA67_DEMO_ASSETS=\"${CMAKE_SOURCE_DIR}/assets_test\"")
add_test(NAME demo_headless COMMAND gta67_demo)
