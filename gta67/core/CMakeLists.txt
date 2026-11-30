# gta67_core: portable, sin dependencias externas ni de plataforma.
add_library(gta67_core STATIC
  src/log.cpp
  src/config.cpp
  src/entity.cpp
  src/clock.cpp
  src/module.cpp
  src/resources.cpp
  src/streaming.cpp
  src/lights.cpp
  src/camera.cpp
  src/particles.cpp
  src/shaders.cpp
  src/renderer.cpp
  src/world.cpp
  src/body.cpp
  src/vehicle.cpp
  src/ped.cpp
  src/traffic.cpp
  src/wanted.cpp
  src/mission.cpp
  src/player.cpp
  src/game.cpp
  src/hud.cpp
  src/menu.cpp
)
target_include_directories(gta67_core PUBLIC include)
target_compile_features(gta67_core PUBLIC cxx_std_20)

if(GTA67_WARNINGS_AS_ERRORS)
  target_compile_options(gta67_core PRIVATE
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Werror>)
endif()
