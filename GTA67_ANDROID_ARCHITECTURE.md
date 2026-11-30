# GTA67_ANDROID_ARCHITECTURE.md — Arquitectura Android ARM64 para GTA 67

> Cómo aprovechar GTA Reversed (commit `7beed6d`, 2026-11-29) para construir GTA 67 en
> Android ARM64 **sin modificar ni reemplazar archivos originales**: todo lo nuevo vive en
> directorios nuevos. Nada de lo aquí diseñado existe aún; no se afirma compatibilidad alguna.

## 0. Principios

1. **Originales intactos**: `source/**`, build, `docs/` y `conan/` no se tocan. Integración
   por extracción referenciada + shims nuevos.
2. **Núcleo sin plataforma**: `gta67_core` no incluye `windows.h`, DX, COM, `HANDLE`,
   direcciones absolutas ni VMT-patching; compila en host (tests) y `arm64-v8a`.
3. **Plataforma como plugin**: Android (`GameActivity`, EGL/GLES, audio, FS, input, JNI)
   cuelga de interfaces HAL con stubs de host para testear en PC.
4. **Assets del usuario**: GTA 67 exige la copia propia de GTA:SA (jamás redistribuir;
   jamás descargar exes de terceros).

## 1. Arquitectura objetivo

```text
APK/AAB (arm64-v8a)
| Kotlin: GameActivity, ciclo de vida, permisos, importador de assets
+-- JNI ---------------------------------------------------------------
| libgta67.so (NDK Clang, libc++, C++23 verificado):
|   A. gta67_platform_android: EGL/GLES3, Oboe/AAudio, táctil+gamepad,
|      AAssetManager+internal storage, MediaCodec, logcat, JNI
|   B. gta67_core (extraído de game_sa): Tasks/Events/Scripts/World,
|      Streaming(política)/Population/Física-Colisión/Audio-lógica/Core
|   C. gta67_rw_gl: shim RenderWare->GLES3 + pipelines custom como shaders
|   D. gta67_tools (opt): ImGui android+opengles3, Tracy
+-- Assets del usuario convertidos: TXD->ETC2/ASTC, WMA/MF->Vorbis/Opus
```

## 2. Árbol nuevo (100% aditivo)

```text
android/                 NUEVO: Gradle, manifest, Kotlin, JNI
  app/build.gradle.kts  settings.gradle.kts  AndroidManifest.xml
  src/main/java/com/gta67/        GameActivity, AssetSetup, UiBridge
  src/main/cpp/jni_bridge.cpp     JNI_OnLoad, ciclo de vida
platform/android/        NUEVO: HAL + backends (dentro de libgta67.so)
  include/gta67/hal/*.h  IFileSystem IThreads IClock IAudioBackend
                         IGraphicsDevice IInput IVideo ILog
  src/  android_fs.cpp threads.cpp clock.cpp audio_oboe.cpp gfx_gles3.cpp
        input_touch.cpp video_mediacodec.cpp log_logcat.cpp
  egl/ rw_gl/            contexto EGL, shim RW->GLES3, shaders, pipelines
platform/host_stub/      NUEVO: stubs PC (FS carpeta, audio nulo/WAV, input script)
core/                    NUEVO: gta67_core (extracción curada, sin PCH Win32)
  CMakeLists.txt  include/  src/  tests/
conan/profiles/android-armv8.txt       NUEVO (plantilla en S6)
cmake/toolchain-gta67-android.cmake    NUEVO (delega en NDK + flags)
docs/gta67/              ADRs, mapas de extracción, matrices de validación
```

Regla de extracción: cada fichero de `core/` declara `Origen: source/game_sa/...@7beed6d` y
adaptaciones (LP64, IO inyectado, sin `StaticRef`). Prohibido: `InjectHooks`, `0x..`,
`plugin::Call`, backends DX/DSound/COM.

## 3. HALs (contratos mínimos)

```cpp
struct IFileSystem { // assets RO (AAssetManager) + user RW (internal storage)
  virtual std::unique_ptr<IReadStream> openAsset(std::string_view path) = 0;
  virtual std::unique_ptr<IReadWriteStream> openUserFile(std::string_view n) = 0;
  virtual ~IFileSystem() = default; };
struct IThreads { // workers de streaming/audio sobre std::thread
  virtual void runStreamingWorkers(int n, StreamJobQueue&) = 0;
  virtual ~IThreads() = default; };
struct IClock { virtual uint64 nowNs() = 0; virtual ~IClock() = default; };
struct IAudioBackend { // sustituye IDirectSound8/DSCAPS (cf. AEAudioHardware)
  virtual VoiceId playPcm(PcmBuffer, PlayParams3D) = 0;
  virtual void setListener(Pose) = 0; virtual ~IAudioBackend() = default; };
struct IGraphicsDevice { // sustituye IDirect3DDevice9/RwD3D9* de cara al juego
  virtual TextureId uploadTexture(TxdImage) = 0; // DXT->ETC2/ASTC offline
  virtual void drawIndexed(const DrawCall&) = 0;
  virtual void present() = 0; virtual ~IGraphicsDevice() = default; };
struct IInput { // táctil+gamepad+sensores -> estado tipo CPad/CControllerState
  virtual void poll(PadState&, PadState&, SystemKeys&) = 0;
  virtual ~IInput() = default; };
struct IVideo { virtual void play(std::string_view asset) = 0;
  virtual ~IVideo() = default; };
struct ILog { virtual void write(LogLevel, std::string_view) = 0; }; // logcat+spdlog
```

## 4. Integración NDK + CMake + Gradle + Conan

1. Toolchain `cmake/toolchain-gta67-android.cmake`: `ANDROID_NDK` fijado, `ANDROID_ABI=arm64-v8a`,
   `ANDROID_PLATFORM` (revisar 16KB pages: android-35+), `ANDROID_STL=c++_shared`.
2. Perfil Conan `android-armv8.txt` (`os=Android arch=armv8 compiler=clang libcxx=c++_shared`);
   validar `nlohmann/spdlog/imgui/tracy/ogg/vorbis/jpeg-turbo`; Oboe/OpenAL-Soft (ADR-003);
   SDL3 solo si compensa vs GameActivity directo (ADR-002).
3. Gradle `externalNativeBuild.cmake` (`core/` + `platform/android/`), `abiFilters=['arm64-v8a']`,
   AndroidX `GameActivity`, assets en `assets/` (+OBB/descarga según tamaño).
4. JNI mínimo: `JNI_OnLoad`, `nativeOnCreate/SurfaceChanged/Frame/Pause/Resume/Touch/Key`,
   AssetManager, ruta internal storage; attach/detach de hilos correcto.
5. Pre-F1 obligatorio: C++23 real del NDK (`<format>` ranges `mdarray` `source_location`),
   CMake >= 4.2 aceptado, `VALIDATE_*` LP64, link 16KB, `c++_shared` vs `_static`.

## 5. Decisiones por subsistema

- **Gráficos**: EGL+GLES3 (Vulkan fuera de alcance inicial). Shim RW->GL
  (`RwCamera/Raster/Texture/Geometry/Frame`, `RwIm2DVertex`->batch quads), fixed-function
  como shaders equivalentes, pipelines custom (`CustomBuilding/DN`, `CustomCarEnvMap`)
  reescritos como materiales; postFX/sombras/mirrors con render targets GLES.
- **Física**: se conserva la custom (`CPhysical`, `CCollision`, `cBuoyancy`, oct/quadtrees);
  timestep fijo 50 Hz (`CTimer`), punto flotante determinista auditable, barrido NEON,
  escalado de densidades/LOD a CPU móvil.
- **IA**: `Tasks/Events/DecisionMakers/PedIntelligence/PathFind` como lógica portable;
  presupuestos por frame (IA time-sliced), radios/densidades de `PopCycle`/`CarCtrl`
  parametrizables por perfil de dispositivo.
- **Mundo dinámico**: `CWorld`+sectores, `CStreaming` (política) sobre workers POSIX y
  `AAssetManager`/OBB, `FileLoader` con IO inyectado, clima/hora (`Weather/TimeCycle/Clock`),
  guardado con packing LP64 revalidado (`long`->tipos fijos).
- **Audio**: HAL nueva + entidades/managers existentes; Vorbis/Wave portados; bancos
  WMA/MF se transcodifican offline (no se portan decoders Windows).
- **Input/UI**: táctil (stick/botones virtuales, gestos cámara) + gamepad Android ->
  `PadState`; menús con perfil móvil; ImGui `android`+`opengles3` para toolsmenu.
- **Vídeo**: MediaCodec (o prerenders H.264/AV1 incluidos) en lugar de DirectShow.

## 6. Plantilla de perfil Conan Android (punto de partida, a validar)

```ini
[settings]
os=Android
os.api_level=29
arch=armv8
compiler=clang
compiler.version=<clang-del-NDK-fijado>   # verificar contra NDK elegido
compiler.libcxx=c++_shared
compiler.cppstd=23
build_type=Release
[options]
&:use_sdl3=False
&:standalone=False
&:unity_build=False
[conf]
tools.cmake.cmaketoolchain:generator=Ninja
tools.cmake.cmaketoolchain:user_toolchain=["cmake/toolchain-gta67-android.cmake"]
```

## 7. Hoja de ruta (fases, hitos y criterios de salida)

- **F0 Fundaciones (S)**: árbol nuevo, toolchain, perfil Conan, app `GameActivity` que carga
  `libgta67.so` y pinta un frame EGL. Salida: APK instala, logcat limpio, CI compila host+ARM64.
- **F1 Núcleo portable (L)**: `gta67_core` con Core/Scripts-parsers/Texto/Maths/Clock/Weather-datos
  + tests host; PCH partido; guía LP64. Salida: tests verdes host+dispositivo, 0 includes Win32/DX.
- **F2 HAL base + streaming (M)**: FS/assets, hilos, reloj, log; `FileLoader`+parsers y `CStreaming`
  (política) cargando un distrito de prueba. Salida: benchmark MB/s, sin ANR, memoria acotada.
- **F3 Render mínimo (L)**: shim RW->GLES3: raster/textura/geometría estática + cámara libre.
  Salida: malla+textura convertida en pantalla a 30fps en gama media.
- **F4 Mundo estático jugable-mirable (M)**: IPL/zonas/colisiones estáticas, skybox, HUD texto.
  Salida: paseo con cámara, streaming por sectores, guardado/carga básico.
- **F5 Física (M)**: `CPhysical`/colisiones/buoyancy + timestep 50 Hz + vehículo/peón de prueba.
  Salida: test de determinismo (hash de sim) estable entre corridas.
- **F6 IA + población (L)**: Tasks/Events/PathFind/PedGroups/`CarCtrl`/`PopCycle` con LOD móvil.
  Salida: calle viva (peds+tráfico) a fps objetivo con presupuesto IA medido.
- **F7 Audio (M)**: HAL Oboe/AAudio, mezcla 3D, radio/Vorbis, bancos transcodificados.
  Salida: mezcla sin glitches, pausa con ciclo de vida.
- **F8 Input móvil + menús (M)**: táctil/gamepad, frontend adaptado, toolsmenu ImGui móvil.
  Salida: jugable sin teclado en 3 tamaños de pantalla.
- **F9 Misiones/scripts (M)**: VM SCM completa + contenido inicial GTA 67. Salida: misión E2E.
- **F10 Packaging/perf (M)**: ETC2/ASTC, OBB/descarga, 16KB, térmica, perfiles bajo/medio/alto.
  Salida: AAB firmable, fps/memoria/batería dentro de presupuesto en 3 dispositivos.
- **F11 Contenido GTA 67 (continuo)**: mundo/misiones/arte propios sobre la base. Salida: hitos de juego.

Dependencias: F1 desbloquea F2/F5/F6; F3 desbloquea F4; F4+F5 desbloquean F6; F7/F8 en
paralelo desde F2; F9 tras F5+F6; F10 continuo desde F3 (medir pronto).

## 8. Riesgos y mitigaciones

| Riesgo | Mitigación |
|---|---|
| Volumen de desacople (VMT/direcciones en 700+ ficheros) | Extracción incremental por sistema + stubs host; medir % core limpio |
| Render RW fixed-function -> shaders | Shim mínimo primero; pipelines custom uno a uno con capturas de referencia |
| LP64 (`long`, uniones, `VALIDATE_*`) | Tipos fijos + tests de layout/packing + corpus binario de regresión |
| Divergencia upstream (fork avanza) | `Origen: ...@commit` por fichero; re-syncs periódicos y pequeños |
| Recetas Conan/NDK/CMake incompatibles | Fijar versiones probadas; vendorizar lo crítico; CI host+ARM64 desde F0 |
| Assets (DXT, WMA, tamaño, legalidad) | Pipeline offline de conversión; importador desde copia del usuario |
| Rendimiento móvil | Presupuestos por fase (draw calls, IA ms, memoria); perf desde F3 |

## 9. Entregables de diseño por fase (mínimos)

ADRs (`docs/gta67/adr-*.md`), mapa de extracción (`extraction-map.md`), matriz
`VALIDATE_LP64`, corpus de regresión binaria, pipeline `tools/convert_assets.py`
(TXD->ETC2/ASTC, audio->Vorbis/Opus), app de importador de assets, CI dual host/ARM64.
