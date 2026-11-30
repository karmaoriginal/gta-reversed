# ANDROID_PORTABILITY.md — Portabilidad a Android ARM64 (GTA 67)

> Commit `7beed6d` (2026-11-29). Inspección estática; no se intentó compilar.
> Veredicto: GTA Reversed NO funciona en Android, NO compila para Android tal cual,
> y NO contiene ninguna capa, backend, toolchain o manifiesto Android.

## 1. Auditoría negativa (verificado)

- `source/app/platform/android/` y `source/app/platform/linux/` (listados como includes
  en `source/CMakeLists.txt`): NO existen en disco.
- `AndroidManifest.xml`, `*.gradle*`, `*.java`, `*.kt`, `*ndk*`: 0 ficheros.
- Includes GLES/EGL/Vulkan/JNI/AAsset/ANative/GameActivity/AAudio/OpenSL/Oboe: 0 reales.
- `CMAKE_ANDROID_*`, `CMAKE_SYSTEM_NAME Android`, `arm64-v8a`, `aarch64`: 0 menciones.
  Único `CMAKE_SYSTEM_NAME` = `Windows` (`toolchain-msvc-wine.cmake`).
- Perfil Conan Android: no existe (solo `windows-msvc.txt`, `wine.txt` = MSVC x86/Windows).
- Entradas móviles (`android_main`, `JNI_OnLoad`): 0. Entradas reales: `DllMain` + `WinMain`.
- Táctil/sensores/háptico en `Pad_SDL.cpp`/`SDLWrapper.cpp`: 0 (gamepad comentado).
- Audio no-Windows enlazable: no (OpenAL sin paquete/link/headers; DSound/MF/WMA estructurales).
- Juego standalone: no (`standalone=[False,'dump_hooks_only']`; el exe solo vuelca
  `hooks.json` o sale con error 1).

## 2. Bloqueos

### 2.1 Ejecutable original (estructural)

Plugin `.asi` inyectado en el Compact exe x86 de Windows: 28.082 direcciones absolutas
(`StaticRef`, `RH_ScopedInstall` x~820, `plugin::Call<0x..>`), `int` como puntero
(`GetBaseAddress-0x400000`), reescritura de VMTs, `__thiscall/__stdcall/__cdecl`
(69 ficheros), `VALIDATE_SIZE/OFFSET` x86 (727 ficheros), `__asm` (4), `DllMain`,
scan de DVD `GTA_SAN_ANDREAS`. En ARM64 no existe ni el binario ni el ABI ni el proceso.
Solo se resuelve por extracción + re-homing (ver arquitectura).

### 2.2 Núcleo Windows (código + enlace)

PCH global con `winincl.h`+`d3d9.h`+`dinput.h` (todas las TUs) · `CdStream` overlapped
(`HANDLE`/`OVERLAPPED`/`CreateFileA`/`ReadFile`/`CreateThread`) · `CFileMgr`
(`SHGetFolderPathW`, `"GTA San Andreas User Files"`, `_wchdir`, `\`, `MAX_PATH`) ·
`oswrapper` solo-win · `WinMain/WndProc/VideoMode/WindowedMode` (~1.700 líneas D3D9) ·
DirectShow/COM · DSound/DInput/MF/WMA · dbghelp/Winmm · `/SUBSYSTEM:WINDOWS` + 7
system-libs inexistentes en NDK. Detalle: `DEPENDENCIES.md`.

### 2.3 Render sin backend portable

RenderWare 3.x driver D3D9 + dispositivo fijo (`0xC97C28`), `RwD3D9Vertex` en
sprites/postfx, pipelines custom D3D9, `USE_D3D9` global, ImGui `impl_dx9`.
GLES3/Vulkan exige contexto EGL bajo `GameActivity`, shaders propios y reimplementar
los pipelines custom. Es el bloque P1 mayor en líneas.

### 2.4 Modelo 32-bit vs ARM64 (LP64)

Punteros 64-bit, `long` 64-bit (en Windows `long` = 32-bit: auditar todo `long`
serializado), distinto alineamiento/relleno: revalidar `VALIDATE_*`, pools,
`*SaveStructure`, parsing binario (DFF/TXD/COL/IFP/IMG) y uniones con punteros.
A favor: LE en ambos. Auditar intrínsecos x86/asm en: `Base.h`, `WinPs.cpp`,
`WindowedMode.cpp`, `PlayerPed.cpp`, `PathFind.cpp`, `rwplcore.h`, `Shadows.cpp`,
`oswrapper.h`; planificar ruta NEON.

### 2.5 Requisitos plataforma (a verificar en implementación)

`arm64-v8a` 64-bit · page-size 16 KB (Android 15+: ELF/`mmap`, alineación de
streaming) · scoped storage (`AAssetManager` RO + internal storage) ·
`GameActivity`+EGL+JNI · texturas ETC2/ASTC (los TXD DXT de PC no valen tal cual) ·
ciclo de vida (`onPause` → teardown audio/GL) · presupuesto térmico/CPU móvil.

## 3. NDK + CMake: lo posible y lo exigible

Posible (tras extraer el núcleo): librería `gta67_core` C++23 con NDK Clang + libc++
via toolchain Android + perfil Conan `os=Android arch=armv8 compiler=clang
libcxx=c++_shared`, como `SHARED` JNI (`.so` en `jniLibs/arm64-v8a`), con
ogg/vorbis, json, spdlog(+logcat), tracy, jpeg-turbo y núcleo ImGui. Gradle +
`externalNativeBuild` + `GameActivity`/`NativeActivity` para ventana, ciclo de vida
y assets; audio Oboe/AAudio u OpenAL-Soft; ImGui `android`+`opengles3`.

Exigible antes: partir el PCH (núcleo sin Win32/DX) · eliminar `int`-puntero,
direcciones y VMT-patching del núcleo · HALs nuevas (FS/hilos/audio/input/vídeo/reloj)
· verificar por versión de NDK: C++23 (`<format>`, ranges, `mdarray`,
`source_location`), CMake ≥ 4.2 aceptado por el flujo Android, recetas Conan
(`sdl/imgui/jpeg-turbo/tracy/spdlog`) para `armv8`, y `c++_shared` vs `c++_static`.

## 4. Qué SÍ podría adaptarse a ARM64 (ordenado por rendimiento/esfuerzo)

1. `Core/` (Vector/Matrix/Quaternion/Pool/Listas), `Maths`, constantes/enums.
2. VM SCM (`Scripts/`: `RunningScript`, `TheScripts`, opcodes; `eScriptCommands.h`
   ya se parsea con Python en `contrib/`).
3. IA de alto nivel: `Tasks/` (lógica; 658 ficheros, auditar punteros/layout),
   `Events/`, `DecisionMakers/`, `PedIntelligence`, `PedGroups`, `PathFind`.
4. Simulación: `Clock/Timer` (lógica 50 Hz), `Weather/TimeCycle` (datos),
   `Population/PopCycle`, `Wanted/Crime`, `Gangs/GangWars`, `Stats`, `Streaming`
   (política request/loaded; reescribir IO), `FileLoader` (parsers con IO inyectado).
5. Formatos: DFF/TXD/COL/IPL/IDE/DAT/IFP/GXT (revalidar packing; TXD→ETC2/ASTC).
6. Audio por encima del HAL: entidades/managers/track loaders (con decoders
   Vorbis/Wave portados; WMA/MF se transcodifican, no se portan).
7. `Memory/CMemoryHeap` (política de heaps; tamaños para RAM móvil).
8. Cálculos de cámara/animación/ragdoll-IK (matemática; auditar SIMD).

## 5. Estimación de esfuerzo por subsistema (orden de magnitud, base unfamiliar)

| Subsistema | Esfuerzo | Cuello |
|---|---|---|
| Toolchain NDK+Conan+Gradle+`GameActivity` mínimo | S | Verificar CMake 4.2/recetas |
| `gta67_core` (núcleo extraído que compila host+ARM64) | L | Desacople direcciones/VMT/PCH |
| HAL FS+hilos+reloj+log | S–M | `AAssetManager`, 16 KB |
| Streaming de assets funcional | M | Workers POSIX, IMG/OBB |
| Audio (HAL+mezcla+decoders portados) | M–L | Sustituir DSound/MF/WMA |
| Input táctil+gamepad → `CPad`/menús | M | UX móvil desde cero |
| Render RW→GLES3 (shim + pipelines custom) | XL | Fixed-function→shaders |
| PostFX/sombras/mirrors | M–L | Render targets GLES |
| Física/colisiones/buoyancy | M | Determinismo 50 Hz, NEON |
| IA/Tasks/Events/Population | M–L | Volumen (800+ ficheros), LOD móvil |
| Scripts SCM + misiones | M | VM + contenido |
| Guardado/carga | S–M | `long`/packing LP64 |
| Vídeo cutscenes | S–M | MediaCodec o prerender |
| Toolsmenu móvil | S | Backends ImGui |
| Packaging/perf (ETC2/ASTC, memoria, térmica) | M | Medición en dispositivo |

## 6. Conclusión

No hay atajo: el árbol actual no admite "un perfil más". El plan viable es extraer lo
portable (§4) a `gta67_core`, construir la plataforma Android como código nuevo e
independiente, y reintegrar gráficos→física→IA→mundo en fases medibles (roadmap en
`GTA67_ANDROID_ARCHITECTURE.md`). Todo coste serio está en render y desacople del exe.
