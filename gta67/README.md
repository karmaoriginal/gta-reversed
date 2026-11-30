# GTA 67 — Versión experimental (Android ARM64 + host)

Implementación nueva e independiente inspirada en el análisis de GTA Reversed
(ver `../REVERSED_ANALYSIS.md`, `../ANDROID_PORTABILITY.md`, `../DEPENDENCIES.md`,
`../GTA67_ANDROID_ARCHITECTURE.md`). No modifica ni incluye código original del
repositorio: todo el código GTA67 vive bajo este directorio `gta67/`.

## Estructura

```text
gta67/
├── README.md               Este archivo
├── GTA67_PROGRESS.md       Tracker de fases F0–F11 (fuente de verdad del avance)
├── CMakeLists.txt          Build raíz (host + tests). Android usa android/app + NDK
├── .gitignore              Artefactos de build locales
├── core/                   gta67_core: módulos, entidades, eventos, reloj, config,
│                           log, math, HAL interfaces. 100% portable, testeado en host
├── platform/
│   ├── host_stub/          Implementaciones host (FS carpeta, audio nulo, gfx nulo…)
│   └── android/            Implementaciones Android (GameActivity/JNI/EGL/GLES3/Oboe)
├── android/                App Android (Gradle, Manifest, Kotlin, JNI bridge)
├── docs/                   F0_STATUS.md + docs/gta67 (ADRs, mapas de extracción)
└── tools/                  Utilidades (generadores de assets de prueba, conversores)
```

## Requisitos de build (host, verificado en sandbox Debian 12, g++ 12.2)

- Compilador C++20 (g++ >= 11 o Clang >= 14). Nota: g++ 12 no trae `<format>`;
  el core usa C++20 estricto sin `<format>` ni `<mdarray>`.
- CMake >= 3.20 + Ninja/Make (en sandbox: `pip install cmake ninja`).
- Sin dependencias externas: framework de tests propio (`core/tests/mini_test.h`).

## Compilar y probar (host)

```sh
export PATH="$HOME/.local/bin:$PATH"   # si cmake/ninja vienen de pip --user
cmake -S gta67 -B gta67/build-host -G Ninja -DGTA67_BUILD_TESTS=ON
cmake --build gta67/build-host
ctest --test-dir gta67/build-host --output-on-failure
```

## App Android (requiere máquina con SDK/NDK; bloqueado en este sandbox)

Ver `android/README.md`. Genera `libgta67.so` (arm64-v8a) vía Gradle
`externalNativeBuild` + NDK. El sandbox no tiene SDK ni puede descargarlo
(sin acceso a dl.google.com): el APK queda documentado, no generado aquí.

## Licencias / recursos

Código GTA67: nuevo, escrito para este proyecto. Recursos de prueba: generados
proceduralmente (`tools/`), sin material protegido. Se requiere copia propia de
GTA:SA para cualquier uso con assets originales (no incluidos ni descargados).
