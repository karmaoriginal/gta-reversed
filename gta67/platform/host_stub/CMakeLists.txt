# Implementación de la HAL para host (tests): sin dependencias de plataforma.
add_library(gta67_platform_hoststub STATIC
  src/file_audio.cpp
  src/host_fs.cpp
  src/null_audio.cpp
  src/null_graphics.cpp
  src/script_input.cpp
)
target_include_directories(gta67_platform_hoststub PUBLIC include)
target_link_libraries(gta67_platform_hoststub PUBLIC gta67_core)

if(GTA67_WARNINGS_AS_ERRORS)
  target_compile_options(gta67_platform_hoststub PRIVATE
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Werror>)
endif()
