# Stubs EGL/GLES3/ANativeWindow (solo host)

Estos stubs existen para **chequear sintaxis y tipos** de
`platform/android/src/gles_device.cpp` en máquinas sin NDK:

```sh
g++ -std=c++20 -Wall -Wextra -Wpedantic -DGTA67_HOST_GLES_CHECK \
  -I gta67/core/include \
  -I gta67/platform/android/include \
  -I gta67/platform/android/stubs \
  -c gta67/platform/android/src/gles_device.cpp
```

Lo que SÍ verifican: sintaxis C++, tipos del código propio, firmas contra
las declaraciones stub (copiadas del API estable de Khronos/NDK).

Lo que NO verifican: comportamiento EGL/driver real, `android_main.cpp`
(glue Java/Looper/input) ni el empaquetado Gradle. Todo eso exige NDK +
dispositivo/emulador (ver `docs/gta67/android-build.md`).

**Nunca** incluir este directorio en el build Android: el `CMakeLists.txt`
del NDK no lo referencia.
