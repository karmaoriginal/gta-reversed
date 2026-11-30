# Plataforma Android: solo NDK.
if(NOT ANDROID)
  message(FATAL_ERROR "gta67_platform_android requiere toolchain Android (Gradle/NDK)")
endif()

add_library(gta67_platform_android STATIC
  src/aaudio_device.cpp
  src/android_log.cpp
  src/android_fs.cpp
  src/touch_input.cpp
  src/gles_device.cpp
  src/android_main.cpp
)
target_include_directories(gta67_platform_android PUBLIC
  include
  ${ANDROID_NDK}/sources/android/native_app_glue
)
target_link_libraries(gta67_platform_android PUBLIC gta67_core log android)
