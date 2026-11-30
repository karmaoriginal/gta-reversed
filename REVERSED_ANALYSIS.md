# REVERSED_ANALYSIS.md — Análisis técnico de GTA Reversed (base para GTA 67)

> **Proyecto:** GTA 67 — Modificación ambiciosa de GTA San Andreas para Android ARM64
> **Objeto de estudio:** `gta-reversed/gta-reversed` (repositorio oficial; este checkout es un fork/clon de trabajo)
> **Commit analizado:** `7beed6d04dc4a113dcce06e096c1d432882896de` (2026-11-29)
> **Método:** inspección estática del código, sistema de build y documentación. **No se compiló nada, no se
> modificó ningún archivo original y no se descargó ningún ejecutable**, conforme a las restricciones del encargo.
> **Fecha del análisis:** 2026-11-30.

---

## 1. Qué es GTA Reversed (verificable en `README.md`)

GTA Reversed **no es un juego standalone ni un motor portable**. Es, literalmente (cita de `README.md`):

- Un proyecto para **revertir GTA San Andreas por completo** y reescribir/documentar cada función.
- El build produce **una DLL que se inyecta en GTA:SA mediante un ASI loader**; las funciones del juego se
  sustituyen por las revertidas y el juego "se comporta igual".
- El objetivo declarado es seguir revirtiendo **hasta poder compilar un ejecutable standalone** (meta futura, no actual).
- **Requiere el "Compact exe" de GTA SA PC** (exactamente `5'189'632` bytes / 4.94 MiB) y los assets originales del juego.
- Progreso estimado en el README: **~50–60 %** (ver §5: la telemetría automática reporta una cifra distinta; se explica la discrepancia).

**Conclusión 1 (firme):** GTA Reversed es hoy un **mod C++ en forma de plugin ASI para el ejecutable x86 de Windows
de GTA:SA PC**. Cualquier plan para GTA 67 debe partir de esa realidad, no de la idea de "un motor listo para portar".

---

## 2. Mapa de estructura del repositorio (medido, no estimado)

### 2.1 Tamaño

| Métrica | Valor (medido con `find`/`wc`) |
|---|---|
| Ficheros bajo `source/` | 2.340 |
| Ficheros `.cpp` | 1.039 |
| Ficheros `.h`/`.hpp` | ~1.297 |
| Ocurrencias de direcciones hardcodeadas `0x…` (6+ dígitos) en `source/` | **28.082** |
| Menciones `STANDALONE` en `source/` | 15 ficheros |
| Ficheros con `__thiscall`/`__stdcall`/`__cdecl` | **69** |
| Ficheros con `windows.h`/`WIN32`/`HMODULE`/`DllMain`/convenciones x86 | **94** |
| Ficheros con `VALIDATE_SIZE`/`VALIDATE_OFFSET`/`plugin::Call*` | **727** |
| Ficheros con `d3d9`/`dinput`/`dsound`/`DirectShow`/`ddraw`/`dxguid` | **39** |

### 2.2 Árbol de primer nivel

```text
gta-reversed/
├── CMakeLists.txt            # Raíz: MSVC/Win32, C++23, Conan presets (ver §6)
├── CMakePresets.json         # Solo incluye ConanPresets.json (generado por Conan)
├── conanfile.py              # Receta Conan: deps, opciones (sdl3, unity, standalone, tracy…)
├── setup.py                  # Wrapper: conan install/build con perfil windows-msvc (o wine en Linux)
├── conan/profiles/           # windows-msvc.txt (os=Windows, arch=x86, msvc 195) y wine.txt
├── contrib/                  # install.py (ASI loader + symlinks, requiere admin), plugins.zip,
│                             # msvc-wine (toolchain para compilar *para Windows* desde Linux), scripts
├── cmake/doxygen/            # Solo documentación
├── docs/                     # CodingGuidelines, HookRegistration, ScriptCommandReversing,
│                             # ReversedClasses.md (autogenerado), hooks.json (autogenerado)
├── .github/workflows/        # CI: build solo en windows-2025-vs2026, arch x86, Debug/Release
└── source/                   # Todo el código (2.340 ficheros)
    ├── StdInc.h/.cpp         # PCH global: incluye winincl.h + d3d9.h + dinput.h + RenderWare + juego
    ├── Base.h/.cpp           # StaticRef, VALIDATE_*, NOTSA_*, logging, __forceinline/__debugbreak…
    ├── config.h              # BUILD_PC, USE_BUILD_INFORMATION, extensiones NOTSA
    ├── dllmain.cpp/.h        # Punto de entrada DLL: DllMain + InjectHooksMain()
    ├── PluginBase.h/.cpp     # plugin::Call/CallMethod/GetBaseAddress (int como puntero, x86)
    ├── InjectHooksMain.cpp   # ~1.537 líneas, ~820 registros de hooks (ver §4)
    ├── app/                  # Bucle de app, plataforma Win32, SecuROM stubs
    ├── extensions/           # Utilidades NOTSA (debug/dbghelp, CommandLine, configs…)
    ├── game_sa/              # El juego revertido (la inmensa mayoría del código)
    ├── oswrapper/            # Abstracción OS: SOLO existe oswrapper_win.cpp (Win32)
    ├── reversiblehooks/      # Framework de hooks reversibles (núcleo del proyecto)
    ├── reversiblebugfixes/   # Bugfixes conmutables
    └── toolsmenu/            # Menú debug ImGui (backend DX9 + Win32/SDL3)
```

### 2.3 `source/game_sa` por subsistema (recuento de ficheros)

| Subsistema | `.cpp` | `.h` | Total | Rol |
|---|---:|---:|---:|---|
| `Tasks/` | 321 | 337 | **658** | IA de peds/vehículos (máquina de tareas jerárquica) |
| `Events/` | 84 | 94 | **178** | Sistema de eventos/decisiones de IA |
| `Audio/` | — | — | **117** | Motor de audio AE* (DirectSound8 + decoders) |
| `Fx/` | 56 | 64 | **120** | Partículas/efectos |
| `RenderWare/` | — | — | **88** | Headers RW 3.x (driver D3D9) + ayudas D3D |
| `Entity/` | 30 | 31 | **61** | CEntity/CPhysical/CPed/CVehicle/CObject… |
| `Scripts/` | 38 | 5 | **51** | VM SCM (RunningScript/TheScripts) + script commands |
| `Collision/` | 18 | 20 | **38** | Colisiones (ColStore, ColAccel, ColModel…) |
| `Animation/` | 9 | 15 | **25** | AnimBlend, IFP, jerarquías HAnim |
| `Models/` | 12 | 12 | **24** | ModelInfo, TxdStore, Streaming de modelos |
| `Pools/` | 0 | 19 | **19** | Pools de entidades (headers) |
| `Pipelines/` | — | — | **10** | CustomBuilding/DN, CustomCarEnvMap (D3D9) |
| `Core/` | — | — | **~36** | Vector/Matrix/Quaternion/Pool/Listas… (casi portable) |
| `Memory/` | — | — | **6** | CMemoryHeap + MemoryMgr (heaps del juego) |
| `Frontend/` | 6 | 2 | **8** | Menús |
| `DecisionMakers/` | 5 | 5 | **10** | Decision makers de IA |
| `Text/` | 4 | 4 | **8** | GXT/Textos |
| `Interior/` | 7 | 12 | **19** | Interiores |
| `Plant/` | 4 | 4 | **8** | Vegetación |
| `Ragdoll/` | 4 | 5 | **9** | IK/ragdoll |
| `Conversations/` | 4 | 4 | **8** | Conversaciones ped↔jugador |
| `Attractors/` | 3 | 12 | **15** | Atractores de peds |
| Raíz `game_sa/` | — | — | **~resto** | CGame, CWorld, CRenderer, CStreaming, CTimer, Pad, Font, Hud, Radar, PathFind, Wanted, Weather, TimeCycle, PostEffects, Shadows, VehicleRecording, Replay, StuntJump, Garages, Pickups, Ropes, Skidmarks, Checkpoints, Créditos… |

### 2.4 `source/app` (capa de aplicación/plataforma)

```text
source/app/
├── app.h/.cpp, app_game.h/.cpp, app_camera.cpp, app_light.h/.cpp  # Estado, game-loop, cámara, luces
├── app_input.h/.cpp, app_debug.h/.cpp                            # Input y logging/debug
├── platform/
│   ├── platform.h/.cpp, SDLWrapper.hpp/.cpp, preset_view.cpp     # API Rs* + bomba de eventos SDL3
│   └── win/                        # EXCLUSIVO Windows (no hay android/ ni linux/ en disco)
│       ├── WinMain.cpp/.h          # WinMain, MessageLoop, detección DVD, already-running…
│       ├── WinPlatform.cpp/.h      # ps* (ventana, timer, pantalla…)
│       ├── WinPs.cpp               # Backend plataforma (D3D9/SDL/DInput/DShow…)
│       ├── WndProc.cpp/.h          # Procedimiento de ventana Win32
│       ├── WinInput.cpp/.h         # DirectInput8 (solo si NOTSA_USE_SDL3 está OFF)
│       ├── VideoMode*.cpp/.h       # Modos de vídeo + diálogo Win32
│       ├── WindowedMode.cpp/.hpp   # Hack de modo ventana D3D9 (~1.700 líneas)
│       ├── winincl.h               # windows.h capado + mmsystem (DirectSound)
│       └── VideoPlayer/            # Reproductor DirectShow/COM (cutscenes/logo)
└── securom/Securom.h/.cpp          # Stubs de telemetría SecuROM (trap/trigger display)
```

**Verificación importante:** `source/CMakeLists.txt` lista como include dirs `app/platform/android/` y
`app/platform/linux/`, **pero esos directorios no existen en disco** (comprobado con `ls`). Son restos/aspiraciones,
no código. No hay capa Android ni Linux.

### 2.5 Infraestructura de hooks y debug

- `source/reversiblehooks/`: `RHManager`, categorías, `StaticOneWayHook`/`StaticTwoWayHook`, `VirtualHook`,
  `VMTRedirectHook`, `ScriptCommandHook`, `NullHook` (modo standalone), `VMTInfo`. Es el mecanismo que redirige cada
  función del juego hacia la reimplementación (o viceversa para comparar).
- `source/reversiblebugfixes/`: fixes conmutables (`Bugs.hpp`, `ReversibleBugFix.hpp`).
- `source/toolsmenu/`: UI ImGui de depuración con decenas de `DebugModules` (audio, streaming, colisiones, hooks,
  scripts…). **65 ficheros mencionan ImGui**; el renderer (`UIRenderer.cpp`) usa `imgui_impl_dx9` + `GetD3D9Device()`
  y `#include <Windows.h>`: es exclusivamente DX9/Win32 hoy.
- `source/oswrapper/`: `oswrapper.h` (API OS estilo GTA: ficheros, mutex, semáforos, hilos, tiempo) con **una sola
  implementación: `oswrapper_win.cpp`** (CreateFileA/ReadFile/WriteFile, CreateMutex/Semaphore/Thread,
  QueryPerformanceCounter, `__stdcall`…). Es el molde natural para un futuro `oswrapper_android.cpp`.

---

## 3. Motor, dependencias y sistemas reconstruidos

### 3.1 Motor de render: RenderWare 3.x + Direct3D 9 (fijo, sin alternativa)

Evidencia:

- `source/StdInc.h` incluye `d3d9.h`, `dinput.h` (bajo `_WIN32`) y todo `RenderWare/rw/*`.
- `RenderWare/rw/rwcore.h` y `rwplcore.h` son los headers del **driver D3D9 del RenderWare SDK** (los comentarios citan
  rutas `C:/daily/rwsdk/driver/d3d9/...`, `rwID_PCD3D9`, `RwD3D9Vertex`, `RwD3D9Metrics`…).
- `RenderWare/RenderWare.h` expone `GetD3D9Device()` leyendo `*(IDirect3DDevice9**)0xC97C28`, más matrices vista/proyección D3D.
- `CSprite2d::SetVertices`, `CSprite::Set4Vertices2D`, `CPostEffects`, `CStencilShadows`, `CGamma`… operan con
  `RwD3D9Vertex`, `IDirect3DDevice9`, `D3DCAPS9`, `D3DPRESENT_PARAMETERS`.
- Pipelines custom (`Pipelines/CustomBuilding*`, `CustomCarEnvMap*`) son código D3D9/RW PC.
- `source/CMakeLists.txt` define `USE_D3D9` y enlaza `d3d9;ddraw;dxguid;Winmm;strmiids`.

**No existe** en el repo ningún backend GLES/EGL/Vulkan, ni include de `<GLES…>`, ni JNI, ni `ANativeWindow`
(búsqueda con límites de palabra: cero resultados reales; solo falsos positivos tipo "Global"/"Goggles").

### 3.2 Motor de audio: AE* sobre DirectSound 8 + Media Foundation + WMA

- Núcleo: `AudioEngine`, `AESound`, `AEAudioUtility`, `AEStreamThread`, `AESmoothFadeThread`, `AudioZones`.
- Hardware: `AEAudioHardware` (con `IDirectSound8*`, `DSCAPS`, `IDirectSound3DListener`), `AEAudioChannel`,
  `AEStaticChannel` (`IDirectSound*`), `AEStreamingChannel`.
- Managers: radio/ambience/cutscene/user-radio/sound (`AERadioTrackManager` con `RADIO_USER_TRACKS`, etc.).
- Loaders/decoders:
  - `AEVorbisDecoder` → `vorbis/vorbisfile.h` (**portable**, vía Conan ogg/vorbis).
  - `AEWaveDecoder` → `winincl.h` + `mmreg.h` (WAVEFORMAT; Windows).
  - `AEMFDecoder` → `mfidl.h`/`mfreadwrite.h`/`mfapi.h` + `VersionHelpers.h` (**Media Foundation, solo Windows**).
  - `AEWMADecoder` → `wmsdk.h`/`wmsdkidl.h` (**Windows Media, solo Windows**).
  - `AEMP3BankLoader`/`AEMP3TrackLoader`, `AEDataStream`, `AEStreamTransformer`.
- Existe un directorio `Audio/OpenAL/` (`OALBase/Buffer/Source`) pero es un **backend incompleto e inerte hoy**:
  `conanfile.py` no declara ningún paquete OpenAL, `source/CMakeLists.txt` no hace `find_package`/link de OpenAL, los
  `.cpp` llaman a `alGenBuffers`/`alGetError`… sin incluir headers `AL/`, y `AEAudioHardware.h` incluye `dsound.h`
  **incondicionalmente**. Solo `AEAudioChannel.*` tiene guardas `USE_DSOUND`. La opción `WITH_OPENAL` existe y se
  auto-activa fuera de Windows (`if(NOT WIN32…)`), pero nada la enlaza ni la completa: **no es una ruta de port viable
  sin trabajo nuevo**.

### 3.3 Input: DirectInput 8 o SDL3 de escritorio

- Sin SDL3: `WinInput` (DirectInput8: `dinput.h`, `DIMOUSESTATE2`, `EnumDevicesCallback`).
- Con SDL3 (default `use_sdl3=True`): `SDLWrapper::ProcessEvents` + `Pad_SDL.cpp` (189 líneas). Auditoría de eventos:
  solo ratón (`BUTTON/MOTION/WHEEL/ADDED/REMOVED`) y teclado (`KEY_DOWN/UP`, scancodes incl. keypad). **Cero manejo de
  táctil** (`SDL_EVENT_FINGER_*`), sensores, hápticos; el bloque de ejes de gamepad está **comentado**. Es SDL3 de
  escritorio sobre ventana Win32/D3D9, no una capa móvil.

### 3.4 Vídeo: DirectShow/COM

`VideoPlayer` usa `dshow.h`, `IGraphBuilder`/`IMediaControl`/`IMediaEventEx`/`IVideoWindow`/`IMediaSeeking`,
`CoInitialize`/`CoCreateInstance`, `#pragma comment(lib, "strmiids.lib")`. Solo Windows.

### 3.5 Ficheros, streaming y threading: Win32 en el núcleo

- `CdStreamInfo.h/.cpp`: `HANDLE`, `OVERLAPPED`, `CreateFileA` + `FILE_FLAG_OVERLAPPED`, `ReadFile` solapado,
  `CreateThread`/`CreateSemaphore`/`WaitForSingleObject*`, hilo `CdStreamThread`. Es el streaming sectorial de los
  `.img` del juego.
- `CFileMgr`: mezcla `FILE*` portable con `SHGetFolderPathW(CSIDL_PERSONAL)`, `"\\GTA San Andreas User Files"`,
  `_wchdir`, `MAX_PATH`, `UTF8ToUnicode`… Rutas con backslash en todo el juego (`"DATA\\GTA.DAT"` en `app.h`, etc.).
- `oswrapper_win.cpp`: ficheros/hilos/mutex/semáforos/tiempo 100 % Win32.
- Hilos de audio (`AEStreamThread`, `AESmoothFadeThread`) y `LoadingScreen`, `MemoryMgr` usan primitivas Win32.
- `extensions/debug.*`: `windows.h` + `DbgHelp.h` (`SymFromAddr`, StackWalk) + `debugapi.h`.

### 3.6 Sistemas de juego reconstruidos (lógica de alto valor para GTA 67)

Revertidos en alto porcentaje según `docs/hooks.json` + inspección (categorías 100 % marcadas como reversed incluyen,
entre muchas: `CWorld` 95 fns, `CStreaming` 94, `CVisibilityPlugins` 84, `CPad` 76, `CCheat` 72, `CCollision` 61,
`CMenuManager` 61, `SurfaceInfos_c` 49…):

- **Mundo/streaming:** `CWorld` (sectores 120×120 + repeat sectors), `CStreaming` (listas request/loaded, canales,
  `ConvertBufferToObject`), `CdStream`, `CStreamingInfo`, `CDirectory`, `FileLoader` (DFF/TXD/COL/IPL/IDE/DAT/IFP/RRR/SCM).
- **Físicas/colisiones:** `CPhysical`/`CEntity`, `CCollision`, `ColStore`/`ColAccel`, `cBuoyancy`, `CQuadTreeNode`/`COctTree`,
  superficies (`SurfaceInfos_c`), `CRopes`, `CBouncingPanel`, `CRealTimeShadowManager`.
- **IA:** `Tasks/` (cientos de `CTaskComplex*`/`CTaskSimple*`: conducir, pelear, huir, entrar/salir de coches,
  secuencias…), `Events/` + `EventHandler`/`GroupEventHandler`, `PedIntelligence`/`PedGroupIntelligence`,
  `DecisionMakers`, `PathFind`/`NodeRoute`/`PatrolRoute`, `PedGroups`/`Formation`/`Cover`, `Attractors`, `Conversations`.
- **Población/tráfico/dinámica:** `CPopulation`, `PopCycle`, `CarCtrl`, `CarAI`, `CarGenerators`, `PedPlacement`,
  `TrafficLights`, `Wanted`/`Crime`, `Gangs`/`GangWars`, `FireManager`, `Explosion`, `Pickups`, `StuntJumpManager`,
  `MovingThings`/`Escalators`/`WindModifiers`, `Birds`, `Rubbish`, `Skidmarks`, `Glass`/FallingGlass, `TagManager`.
- **Scripts:** VM SCM (`CRunningScript`, `CTheScripts`, `StreamedScripts`, `ScriptResourceManager`), opcodes III/VC
  extra (`IMPLEMENT_UNSUPPORTED_OPCODES`), hooks de script commands, `MissionCleanup`.
- **Cámara/clima/tiempo:** `CCamera`/`CCam`/`IdleCam`, `CWeather` (tipos/clima), `CTimeCycle`, `CClock`, `CTimer`
  (timestep 50 Hz: `TIMESTEP_PER_SECOND`), `CGarages`, `CRestart`, `CStats`, `CShopping`, `CGridRef`.
- **Render de juego:** `CRenderer`, `CCoronas`, `CShadows`/`CStencilShadows`, `CMirrors`, `CPostEffects`, `CMBlur`,
  `CClouds`, `CSprite/Sprite2d`, `CFont`, `CHud`, `CRadar`, `CPointLights`/`CBrightLights`, `FxManager`, `GrassRenderer`,
  `CustomCarPlateMgr`/`CustomRoadsignMgr`, `WaterLevel`/`WaterCannons`, `PlantMgr`.
- **Guardado:** `C_PcSave`, `GenericGameStorage`, estructuras `*SaveStructure`.
- **Persistencia/memoria:** `CMemoryMgr` (heaps 64 MiB PC + scratch), `CMemoryHeap`, pools tipados.

### 3.7 Dependencia del ejecutable original (el acoplamiento más profundo)

El proyecto **vive dentro del proceso del Compact exe** y lo asume todo de él:

1. **Direcciones absolutas:** `StaticRef<T>(0x…)` y `reinterpret_cast<…>(0x…)` por todas partes (28k+ ocurrencias);
   p. ej. `dllmain.cpp` lee `*(RwCamera**)0xC1703C` para detectar RenderWare ya iniciado.
2. **Hooks por dirección:** `RH_ScopedInstall(Fn, 0x…)` / `RH_ScopedGlobalInstall(Fn, 0x…)` en `InjectHooksMain.cpp`
   (~820 registros) y en cada `Clase::InjectHooks()`. Las direcciones son del Compact exe x86 concreto.
3. **Llamadas al binario:** `plugin::Call<0x…>`, `CallMethod`, `CallAndReturn`, `CallVirtualMethod` con
   `__thiscall/__stdcall/__cdecl` (69 ficheros), más `GetBaseAddress()/GetGlobalAddress()` con aritmética
   `base − 0x400000 + addr` usando **`int` como puntero** (`PluginBase.cpp`) — truco 32-bit.
4. **VMT patching:** `VirtualHook`, `VMTRedirectHook`, `VMTInfo` reescriben tablas virtuales del exe en memoria.
5. **Layout binario:** `VALIDATE_SIZE`/`VALIDATE_OFFSET` (727 ficheros) clavan tamaños/offsets x86/Win32 de MSVC.
6. **Entrada/salida del proceso:** `DllMain` (`DLL_PROCESS_ATTACH/DETACH`), `.asi` (DLL renombrada) cargada por ASI
   loader + `dinput8.dll` (mouse fix) vía `contrib/install.py` (admin + symlinks) o `plugins.zip`.
7. **Comportamiento del exe:** `IsAlreadyRunning` (evento Win32 + FindWindow), `getDvdGamePath` (scan de unidades
   CD-ROM buscando volumen `GTA_SAN_ANDREAS`), diálogos Win32 de modo de vídeo, `MessageBox` de error.

**Sin el Compact exe x86 de Windows, el código actual no tiene ni direcciones a las que engancharse, ni binario al
que llamar, ni proceso en el que vivir.** Desacoplarlo es el trabajo central de GTA 67 (ver `GTA67_ANDROID_ARCHITECTURE.md`).

---

## 4. Cómo funciona el sistema de hooks (resumen operativo)

1. `DllMain(DLL_PROCESS_ATTACH)` → consola, símbolos, logging, `CommandLine::Load`, configs, `RHManager::CreateInstance()`.
2. `InjectHooksMain()` invoca los `InjectHooks()` de cada clase/namespace (~820 instalaciones).
3. Cada hook declara: categoría (`Global`, `Entity`, `Audio`…), nombre, dirección GTA, puntero a la función propia,
   y opciones (`Reversed`, `Unhooked`, `Locked`, `Overrides`, preservación de registros/stack…).
4. En runtime, el toolsmenu permite conmutar hook↔original por función (two-way hooks) para validar la reversión.
5. `docs/hooks.json` + `docs/ReversedClasses.md` se regeneran en CI ejecutando el binario `dump_hooks_only`.

---

## 5. Progreso real: README vs telemetría

| Fuente | Cifra | Qué mide |
|---|---|---|
| `README.md` | ~50–60 % | Estimación manual antigua, sin fecha ("needs to be updated") |
| `docs/ReversedClasses.md` (autogenerado 2026-11-29) | **94 %** — 8.398/8.949 funciones en 797 categorías; 715 categorías al 100 % | Funciones documentadas+reimplementadas **y enganchadas** |

Ambas pueden ser ciertas a la vez: el 94 % mide *cobertura de hooks registrados*, no *independencia del exe*.
Quedan ~551 funciones sin revertir en ~82 categorías, y —más importante— **todo el conjunto sigue ejecutándose
dentro del exe original**. Para GTA 67, la métrica que importa no es el % de hooks sino el % de sistemas que pueden
vivir sin el exe (ver `ANDROID_PORTABILITY.md`).

### 5.1 Lagunas conocidas (no exhaustivo)

- `standalone: [False, 'dump_hooks_only']` en `conanfile.py`: *"There's no `True` yet, as we can't build a fully
  standalone version yet"*.
- `GTASA_WITH_SANITIZERS`: `message(FATAL_ERROR … not implemented yet)`.
- `GTASA_WITH_CLEO_COMMANDS`: opción declarada pero sin cableado visible en el build.
- `WITH_OPENAL`: `TODO: Remove dsound specific sources`; sin paquete ni link (ver §3.2).
- `source/libs/imgui`: se genera/copia en `conan generate()` (bindings `imgui_impl_sdl3|win32` + `imgui_impl_dx9` +
  `misc/cpp`); no está versionado.
- `app/imgui`, `game_sa/Debug`, `game_sa/Audio/Utility`, `Fx/Blueprints*`, `Tasks/TaskTypes/SeekEntity/` aparecen como
  include dirs pero varios no existen como tales en disco (tolerable en CMake; síntoma de deriva).

---

## 6. Sistema de build (hechos)

- **Raíz `CMakeLists.txt`:** `cmake_minimum_required(4.2.0)`, `CMAKE_GENERATOR_PLATFORM Win32` (MSVC no-Ninja),
  `CMAKE_CXX_STANDARD 23`, runtime MSVC estático, `/bigobj /utf-8`, Edit&Continue (`/ZI`, `/SAFESEH:NO`) salvo
  `NO_EDIT_AND_CONTINUE`.
- **`source/CMakeLists.txt`:** glob de **todas** las fuentes a un único target `gta_reversed` (`MODULE` → sufijo
  `.asi`; `add_executable … WIN32` → `.exe` solo en modo standalone); PCH `StdInc.cpp`; `COMPILE_WARNING_AS_ERROR ON`;
  `/MP /Zc:preprocessor /W3` + supresiones MSVC; flags GCC/Clang mínimos (`-Wall -Wno-switch`); link
  `/SUBSYSTEM:WINDOWS` incondicional; `FetchContent` de `imgui-filebrowser` (red en configure).
- **Conan:** `sdl/3.4.14` (opt), `nlohmann_json/3.12.0`, `spdlog/1.17.0` (std_fmt), `imgui/1.92.9b-docking`,
  `boost/1.91.0` (header-only), `tracy/0.13.1`, `ogg/1.3.5`, `vorbis/1.3.7`, `libjpeg-turbo/3.2.0`
  (detalle + veredicto Android en `DEPENDENCIES.md`).
- **Perfiles:** solo `windows-msvc.txt` (`os=Windows arch=x86 compiler=msvc version=195 cppstd=23 runtime=static`) y
  `wine.txt` (compila **para Windows x86 con MSVC bajo Wine**, `/opt/msvc/bin/x86/cl`; no es un target Linux).
- **CI (`.github/workflows/build.yml`):** matriz única `windows-2025-vs2026 × x86 × {Debug,Release} × {Unity,NoUnity}`.
  El workflow `update-re-progress.yml` ejecuta `bin/Debug/gta_reversed.exe --dump-hooks-to=docs/hooks.json` **en
  Windows** para regenerar la telemetría.
- **C++23 real en uso:** `std::format` (87 usos), `std::ranges` + alias `rng::`/`rngv::` (900+), `std::source_location`,
  `std::span`, `std::mdarray` (audio), `std::source_location`… más extensiones MSVC: `__forceinline`, `__declspec`,
  `__debugbreak`, `__pragma(init_seg(lib))`, `__argc/__argv`, `notsa.natvis`.

---

## 7. Conclusiones para GTA 67 (de este documento)

1. **Base válida como especificación ejecutable**, no como código portable: la lógica de juego (IA, streaming, físicas,
   scripts, población…) es el activo; el envoltorio (hooks, direcciones, Win32, D3D9) es el pasivo.
2. **Nada de Android existe hoy**: sin `platform/android`, sin NDK/Gradle/JNI/manifest, sin GLES, sin audio móvil, sin
   táctil, sin almacenamiento Android. (Afirmar lo contrario sería falso; ver `ANDROID_PORTABILITY.md` con la
   auditoría negativa completa.)
3. **El camino es extracción + re-homing, no port directo**: aislar la lógica portable en una lib `gta67_core`
   compilable para host y ARM64, y construir una capa de adaptación Android nueva e independiente
   (diseño en `GTA67_ANDROID_ARCHITECTURE.md`).
4. **No compilar el proyecto completo para Android ahora**: el sistema de build exige MSVC/Win32/x86/DirectX; intentarlo
   sin el desacople previo solo produciría miles de errores estructurales, no información útil. (No se intentó, según
   lo ordenado.)
