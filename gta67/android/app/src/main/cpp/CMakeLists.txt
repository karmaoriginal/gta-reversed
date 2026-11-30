# Build NDK de libgta67.so (invocado por Gradle externalNativeBuild).
# NO configurar en host: requiere ANDROID_NDK y toolchain Android.
cmake_minimum_required(VERSION 3.22)

if(NOT ANDROID)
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

# native_app_glue del NDK.
add_library(native_app_glue STATIC
  ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)
target_include_directories(native_app_glue PUBLIC
  ${ANDROID_NDK}/sources/android/native_app_glue)

add_library(gta67 SHARED
  # android_main + glue viven en platform/android; aquí solo JNI extra si hiciera falta.
  ../../../../../platform/android/src/jni_bridge.cpp
)
target_link_libraries(gta67 PRIVATE
  gta67_core
  gta67_platform_android
  native_app_glue
  log
  android
  EGL
  GLESv3
  aaudio
)
