# Compilación Android + checklist de dispositivo (F11)

## 1. Requisitos (en tu máquina, no en el sandbox)

- JDK 17, Android SDK (compileSdk 34) + NDK r26 o superior.
- `ANDROID_HOME`/`ANDROID_SDK_ROOT` y `ANDROID_NDK_HOME` definidos.
- Gradle 8.x (el wrapper se añade al generar el proyecto; ver `android/`).

## 2. Compilar e instalar

```sh
cd gta67/android
./gradlew assembleDebug                      # libgta67.so (arm64-v8a) + APK
./gradlew installDebug                       # instala en dispositivo USB
adb shell am start -n com.gta67.game/.MainActivity
```

El `CMakeLists.txt` de `app/src/main/cpp` compila **las mismas fuentes**
de `core/` que el host más `platform/android` (GLES3/EGL, AAsset FS,
táctil, `android_main`), y enlaza `EGL`, `GLESv3`, `log`, `android`.

## 3. Qué verás (corte experimental F11)

- Auto-arranque de la misión "paseo" con ciudad procedural, día/noche,
  tráfico, peatones, HUD (estado, objetivo, minimapa, controles táctiles).
- Render dual (P1): ruta **lit** PBR (GGX + sol + 4 puntuales + fog +
  emisión) para mundo/actores y ruta **unlit** para cielo/partículas/HUD.
- Audio (P2): campana al superar misión, blip al subir wanted y loop de
  motor con pitch según velocidad (vía AAudio, 44.1 kHz estéreo pedido).
- Stick izquierdo = moverse/conducir, botones = acción/salto/freno;
  la misión "recadero" pide conducir al puerto (intersección E).

## 4. Checklist primera ejecución en dispositivo

1. `adb logcat -s gta67:V` (o el tag que use `AndroidLog`): debe mostrar
   `gta67 android boot (F11)`, `gles: init WxH`, `aaudio: init ...`
   y `frame ...` cada 300.
2. Sin surface (fondo): no debe crashear (no-ops seguros).
3. Rotación/pausa/resume: `resize` + re-init de ventana sin crash.
4. FPS: objetivo 30 estables a 720p (ver `perf-budget.md`; el coste CPU
   medido en host es 0.024 ms/frame, el riesgo es fill-rate GPU).
5. `DrawStats` por logcat si se añade (pendiente: exponer en HUD debug).

## 5. Estado de verificación honesto

| Pieza                              | Estado host | En dispositivo |
|------------------------------------|-------------|----------------|
| core + Game + demo headless        | ✅ 97/97 + demo OK | igual código |
| `gles_device.cpp` (lit PBR+unlit)  | ✅ `-c` contra stubs | ⚠️ sin probar |
| `aaudio_device.cpp` (PCM I16)      | ✅ `-c` contra stubs | ⚠️ sin probar |
| mixer/synth/WAV (mismo código)     | ✅ 20 tests + WAV real | igual código |
| `android_main.cpp` (glue/Looper)   | ❌ exige NDK | ⚠️ sin probar |
| Gradle/APK/arm64                   | ❌ sin SDK en sandbox | ⚠️ sin probar |

## 6. Limitaciones conocidas del corte experimental

- Sin avoidance peatonal ni navmesh: peatones/polis atraviesan edificios.
- Sin guardado. Audio sin pausa: al pausar la app el loop de motor sigue
  sonando (el HAL no tiene pausa; pendiente `suspend()/resume()`).
- HUD táctil visual; el mapeo stick/botones vive en `touch_input.cpp`.
- Primera compilación NDK puede pedir ajustes menores de toolchain
  (versiones Gradle/NDK): documentarlos aquí al probar.
