cmake_minimum_required(VERSION 3.20)

project(gta67 VERSION 0.1.0 LANGUAGES C CXX)

# C++20 estricto: g++ 12 (sandbox) no trae <format>; nada de <format>/<mdarray>.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(GTA67_BUILD_TESTS "Build host unit tests" ON)
option(GTA67_BUILD_DEMO "Build headless integration demo" ON)
option(GTA67_WARNINGS_AS_ERRORS "Treat warnings as errors (core only)" OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# Warnings sanos en GCC/Clang (MSVC no es target de gta67).
add_compile_options(
  "$<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-Wall;-Wextra;-Wpedantic>"
)

add_subdirectory(core)
add_subdirectory(platform/host_stub)

if(GTA67_BUILD_TESTS)
  enable_testing()
  add_subdirectory(core/tests)
endif()

if(GTA67_BUILD_DEMO)
  add_subdirectory(demo)
endif()
