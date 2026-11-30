# App Android GTA67 (arm64-v8a, GLES3)

Esqueleto funcional de la app. Entrada: `NativeActivity` + `native_app_glue`
(sin dependencias externas: solo NDK). La migración a GameActivity + UI Kotlin
llega en F9.

## Estado de verificación (honesto)

- **NO compilado en sandbox**: sin JDK/SDK/NDK y sin red a dl.google.com.
- Código limitado a APIs NDK estables (`native_app_glue`, `AAssetManager`,
  `logcat`, `clock_gettime`, EGL/GLES3). EGL real se inicializa en F4; el
  esqueleto gestiona ventana/ciclo de vida y corre el core.
- Compilar en máquina con Android SDK + NDK (ver pasos abajo) es requisito
  previo a F11.

## Compilar (máquina real)

Requisitos: JDK 17, Android SDK (platform-34, build-tools), NDK r26+,
Gradle wrapper (generar con `gradle wrapper` de un Gradle 8.x local).

```sh
cd gta67/android
[ -f local.properties ] || echo "sdk.dir=$ANDROID_HOME" > local.properties
./gradlew :app:assembleDebug
# APK: app/build/outputs/apk/debug/app-debug.apk (arm64-v8a)
```

Versiones fijadas: `compileSdk 34`, `minSdk 29`, `targetSdk 34`, AGP según
`settings.gradle.kts` (ajustar a lo instalado; documentar el cambio).

## Estructura nativa

- `app/src/main/cpp/CMakeLists.txt`: `libgta67.so` = core + platform/android +
  `native_app_glue`. Enlaza `log android EGL GLESv3`.
- `platform/android/src/android_main.cpp`: bucle glue (ventana, input, pausa),
  posee `EventBus/Config/ModuleRegistry/GameClock` + HAL Android.
- `jni_bridge.cpp`: `JNI_OnLoad` + métodos nativos reservados para F9 (sin uso
  con NativeActivity; inofensivos).

## Ciclo de vida implementado

`APP_CMD_INIT_WINDOW` (ventana lista; EGL en F4), `APP_CMD_TERM_WINDOW`,
`APP_CMD_PAUSE/RESUME` (pausa reloj + audio), `APP_CMD_DESTROY`,
`APP_CMD_CONFIG_CHANGED`. Input táctil -> `TouchInput` (mapeo básico; F9 lo completa).
