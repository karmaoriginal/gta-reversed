# Build NDK de libgta67.so (invocado por Gradle externalNativeBuild).
# NO configurar en host: requiere ANDROID_NDK y toolchain Android.
cmake_minimum_required(VERSION 3.22)

# OJO: `ANDROID` solo existe después de project(); antes, se usa
# CMAKE_SYSTEM_NAME (lo fija el toolchain NDK al cargarse).
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Android")
  message(FATAL_ERROR "Este CMakeLists solo se configura con el toolchain Android (Gradle/NDK)")
endif()

project(gta67_android LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Núcleo portable (misma fuente que host; sin tests aquí).
add_subdirectory(../../../../../core gta67_core)
# Plataforma Android (falla si no es __ANDROID__).
add_subdirectory(../../../../../platform/android gta67_platform_android)

# native_app_glue se compila DENTRO del .so (no como lib estática aparte):
# así `android_main` (en gta67_platform_android) siempre resuelve la
# referencia pendiente del glue sin depender del orden de enlace.
add_library(gta67 SHARED
  ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c
  ../../../../../platform/android/src/jni_bridge.cpp
)
target_include_directories(gta67 PRIVATE
  ${ANDROID_NDK}/sources/android/native_app_glue
)
target_link_libraries(gta67 PRIVATE
  gta67_core
  gta67_platform_android
  log
  android
  EGL
  GLESv3
  aaudio
)
