# platform/android — Implementación HAL para Android

Solo compila con NDK (`__ANDROID__`). Nada de este directorio se usa en host.

## Contenido (esqueleto F0/F1; se completa en F3–F9)

- `android_log.*`: `IPlatformLog` -> logcat.
- `android_fs.*`: `IFileSystem` -> `AAssetManager` (assets RO) + internal
  storage (user RW, ruta desde `android_app::activity->internalDataPath`).
- `android_clock.h`: `IClock` -> `clock_gettime(CLOCK_MONOTONIC)`.
- `touch_input.*`: `IInput` táctil básico (mitad izq = stick, arrastre der =
  cámara; botones en F9).
- `android_main.cpp`: bucle `native_app_glue` + ciclo de vida + core.
- `jni_bridge.cpp`: `JNI_OnLoad` + nativos reservados (F9/GameActivity).

F11: `GlesDevice` (EGL + GLES3 unlit, no-ops sin surface) y `android_main`
con `Game` completo integrados. Sintaxis de `gles_device.cpp` verificada
en host contra `stubs/`; `android_main` y el APK exigen NDK + dispositivo
(ver `docs/gta67/android-build.md`).

Pendiente futuro: PBR GPU (shaders.h + Frame UBO), audio Oboe/AAudio,
vídeo MediaCodec, gamepad.

Estado: código escrito contra APIs NDK estables, **APK no generada**
(sandbox sin SDK/NDK). Primera compilación real requerida en máquina
con Android SDK.

