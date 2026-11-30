# DEPENDENCIES.md — Inventario de dependencias de GTA Reversed y veredicto Android (GTA 67)

> **Commit analizado:** `7beed6d04dc4a113dcce06e096c1d432882896de` (2026-11-29). Método: inspección estática de
> `conanfile.py`, `source/CMakeLists.txt`, `CMakeLists.txt`, perfiles Conan, CI y `#include`/usos en `source/`.
> **No se instaló ni compiló ninguna dependencia.**

Leyenda: ✅ portable · ⚠️ portable con trabajo · ❌ bloqueante (sustituir/reescribir).

## 1. Dependencias Conan (versiones fijadas en `conanfile.py`)

| Paquete | Uso (evidencia) | Android ARM64 | Veredicto |
|---|---|---|---|
| `sdl/3.4.14` (opt, default ON) | `SDLWrapper.cpp`, `Pad_SDL.cpp`, backend `imgui_impl_sdl3` | SDL3 soporta Android upstream, pero el repo no trae manifest/Activity/JNI/Gradle, no gestiona táctil (0 eventos `FINGER_*`, gamepad comentado en `Pad_SDL.cpp`) y se combina con DX9+Win32 | ⚠️ mantener lib, reescribir integración |
| `nlohmann_json/3.12.0` | Configs/toolsmenu (2 includes) | Header-only portable | ✅ |
| `spdlog/1.17.0` (`use_std_fmt`) | Logging (`Base.h`, `app_debug.*`) | Portable; añadir sink `logcat` | ✅ |
| `imgui/1.92.9b-docking` | Toolsmenu (65 ficheros), `UIRenderer` | Núcleo portable; backends actuales (`imgui_impl_sdl3\|win32` + `imgui_impl_dx9`, copiados en `generate()`) inservibles en móvil → usar `imgui_impl_android` + `imgui_impl_opengles3` | ⚠️ núcleo sí, backends no |
| `boost/1.91.0` header-only | Un solo uso: `boost/static_string.hpp` en `RListDefs.h` (debug UI) | Portable pero lastra el grafo para un uso menor | ⚠️ eliminar/vendorizar |
| `tracy/0.13.1` | `Tracy.hpp` en PCH, `ZoneScoped` en audio/streaming/loop | Soporta ARM64; verificar cliente en NDK | ✅ verificar |
| `ogg/1.3.5` + `vorbis/1.3.7` | `AEVorbisDecoder.h` → `vorbis/vorbisfile.h` | C portable | ✅ |
| `libjpeg-turbo/3.2.0` | `JPegCompress.cpp` → `jpeglib.h` (screenshots) | Portable, SIMD NEON upstream; verificar receta `armv8` | ✅ verificar |
| `imgui-filebrowser` @`47a1884` (FetchContent GitHub) | Diálogos del toolsmenu | Header-only portable, pero red-en-configure + UI escritorio | ⚠️ opcional en móvil |
| `cmake/[>=4.2.0]` (`tool_requires`) | Configure/build | El repo exige CMake ≥ 4.2.0 (`FATAL_ERROR`); verificar contra el CMake del flujo Android (SDK/Gradle) | ⚠️ verificar |

**Hueco crítico: OpenAL.** Existe `WITH_OPENAL` + `Audio/OpenAL/OAL*.cpp` (llaman `alGenBuffers`/`alGetError`…),
pero `conanfile.py` no declara paquete OpenAL, CMake no lo busca ni enlaza, los `.cpp` no incluyen `AL/` y
`AEAudioHardware.h` incluye `dsound.h` incondicionalmente. **No compila ni enlaza tal cual.** Hay que diseñarlo de
cero (OpenAL-Soft u Oboe/AAudio).

## 2. Librerías de sistema enlazadas (`source/CMakeLists.txt`, todas Windows-only)

| Lib | Uso | Android |
|---|---|---|
| `d3d9` | Todo el render | ❌ → GLES3/Vulkan |
| `ddraw`, `dxguid` | Link legacy PC | ❌ eliminar |
| `strmiids` | DirectShow (`VideoPlayer.cpp` + `#pragma comment(lib,…)`) | ❌ → MediaCodec u otro |
| `Winmm` | Timers multimedia | ❌ → `clock_gettime`/Chrono |
| `dsound` (default en Windows) | `AEAudioHardware/Channel/StaticChannel` | ❌ → Oboe/AAudio u OpenAL-Soft |
| `dbghelp` (WIN32+MSVC) | `extensions/debug.cpp` (`SymFromAddr`) | ❌ → logcat/backtrace |

## 3. APIs de plataforma por header (auditoría de includes)

| API | Evidencia | Android |
|---|---|---|
| Win32 base (`windows.h` via `winincl.h` en el **PCH global**, `shlobj.h`, `VersionHelpers.h`, `debugapi.h`) | Toda TU ve Win32; `SHGetFolderPathW`, diálogos, `MessageBox` | ❌ abstraer tras HAL |
| D3D9 (`d3d9.h` en PCH, `IDirect3DDevice9`, `D3DPRESENT_PARAMETERS`) | Render, sprites, postfx, gamma, `WindowedMode.cpp` (~1.700 líneas), backend ImGui | ❌ reescribir backend |
| DInput8 (`dinput.h` en PCH, `DIMOUSESTATE2`) | `WinInput.*` (ruta no-SDL) | ❌ eliminar |
| DSound8 (`dsound.h`, `DSCAPS`, `IDirectSound8`) | Estructural en clases audio | ❌ reescribir HAL |
| DirectShow (`dshow.h` + COM) | `VideoPlayer/` | ❌ sustituir |
| Media Foundation (`mfidl/mfreadwrite/mfapi.h`) | `AEMFDecoder.*` | ❌ transcodificar a Vorbis/Opus |
| Windows Media (`wmsdk.h`) | `AEWMADecoder.*` | ❌ transcodificar |
| `mmreg.h`/`mmsystem.h` | `AEWaveDecoder.h`, winincl | ⚠️ redefinir structs |
| CRT MSVC (`__argc/__argv`, `_wchdir`, `*_s`, `MAX_PATH`, `.natvis`) | Entrada, `FileMgr.cpp` | ⚠️ `main/JNI`, CRT portable |
| Sync/hilos (`HANDLE`, `OVERLAPPED`, `CreateFile/Thread/Event/Mutex/Semaphore`, `WaitForSingleObject`, `Sleep`, `QueryPerformanceCounter`) | `CdStreamInfo.cpp`, `oswrapper_win.cpp`, hilos audio | ❌ `std::thread`/mutex/CV + workers POSIX |
| FS (`CSIDL_PERSONAL`, `"GTA San Andreas User Files"`, `_wchdir`, scan DVD `GTA_SAN_ANDREAS`) | `FileMgr.cpp`, `WinMain.cpp::getDvdGamePath` | ❌ `AAssetManager` + internal storage |
| UI (`WNDCLASS`, `CreateWindowEx`, `PeekMessage`, `WndProc`, `SystemParametersInfo`) | `WinMain/WndProc/VideoMode*` | ❌ `GameActivity` + EGL |

## 4. Toolchain (README, perfiles, CI)

| Requerido | Android |
|---|---|
| MSVC 195/VS2026, runtime estático (`windows-msvc.txt`, CI `windows-2025-vs2026`) | ❌ NDK = Clang + libc++. Abstraer: `__forceinline` (4 ficheros), `__declspec` (5), `__debugbreak` (3), `__pragma(init_seg)` (1), `__thiscall/__stdcall/__cdecl` (69), `__argc/__argv` (2), `.natvis` |
| `arch=x86` único (perfil + CI + `CMAKE_GENERATOR_PLATFORM Win32`) | ❌ objetivo `arm64-v8a`; modelo 32-bit en direcciones/VMT/`int`-puntero |
| C++23 | ⚠️ verificar por versión de NDK (`<format>`, ranges, `mdarray`, `source_location` en su libc++) |
| CMake ≥ 4.2.0, presets v4 | ⚠️ verificar contra CMake del flujo Android |
| Conan 2 (sin perfil Android en repo) | ⚠️ crear `conan/profiles/android-armv8.txt`; validar recetas `sdl/imgui/jpeg-turbo/tracy/spdlog` |
| `/ZI`, `/SAFESEH:NO`, `/INCREMENTAL`, `/SUBSYSTEM:WINDOWS`, target `MODULE` `.asi`, `WinMain`/`DllMain` | ❌ target Android = `.so` JNI (`add_library(SHARED)`) + toolchain NDK |
| `COMPILE_WARNING_AS_ERROR ON` | ⚠️ ON para `gta67_core`, OFF transitorio en shims |
| FetchContent `imgui-filebrowser` (red en configure) | ⚠️ fijar `FETCHCONTENT_SOURCE_DIR`/vendorizar; prescindible en móvil |
| Perfil `wine.txt` = MSVC x86 bajo Wine, `CMAKE_SYSTEM_NAME Windows` | No es port Linux; confirma que no hay target nativo no-Windows |

## 5. Bloqueos ordenados por criticidad

**P0 (impiden configurar/compilar):** toolchain MSVC+x86 cableada · PCH con Win32/DX (todas las TUs) · 7 system-libs
inexistentes en NDK · `int`-puntero + direcciones absolutas + `VALIDATE_SIZE` x86 (rediseño, no flags).
**P1 (impiden juego funcional):** render D3D9/RW sin backend · audio DSound/MF/WMA/DShow (hueco OpenAL) ·
streaming overlapped + `CFileMgr` Win32 · input sin táctil · vídeo DShow · `standalone` solo `dump_hooks_only`
(diagnóstico `hooks.json`, o error 1; sin `main` de juego).
**P2 (fricción acotada):** backends ImGui · dbghelp → logcat · `boost` 1-uso · `oswrapper` solo-win (molde para
`oswrapper_android.cpp`) · 16KB page-size / scoped storage / 64-bit-only (requisitos plataforma a verificar).

## 6. Veredicto

Nada del árbol actual compila para Android tal cual (P0 es estructural). La estrategia no es "añadir un perfil",
sino **extraer núcleo portable + construir plataforma Android nueva** (ver `GTA67_ANDROID_ARCHITECTURE.md`). Las
dependencias a conservar son: JSON, spdlog (+logcat), Tracy, ogg/vorbis, libjpeg-turbo, núcleo ImGui (nuevos
backends) y SDL3 solo si se justifica frente a `GameActivity` directo. Todo lo demás de §§2–3 se sustituye.
