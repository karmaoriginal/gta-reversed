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

Pendiente (fases): EGL/GLES3 device (F4), audio Oboe/AAudio (F3/F7-perf),
vídeo MediaCodec (F8), mapeo táctil completo + gamepad (F9).

Estado: código escrito contra APIs NDK estables, **compilación no verificada**
(sandbox sin NDK). Primera compilación real requerida antes de F11.
