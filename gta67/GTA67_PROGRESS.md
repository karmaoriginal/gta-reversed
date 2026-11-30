# GTA67_PROGRESS.md — Tracker de fases F0–F11

> Fuente de verdad del avance. Se actualiza al cerrar cada fase. Sin resultados
> inventados: lo verificado dice cómo; lo bloqueado dice por qué.

| Fase | Alcance | Estado | Verificación |
|---|---|---|---|
| F0 | Fundación Android (declarada completa al inicio) | **AUSENTE → reconstruida mínimamente** | Ver `docs/F0_STATUS.md`. No existían artefactos en la rama; se creó base nueva documentada |
| F1 | gta67_core: módulos, entidades, eventos, reloj, config, log, HAL, tests | **Hecha** | 19/19 tests host en verde (ctest), 0 warnings GCC12 `-Wall -Wextra -Wpedantic`. Esqueleto Android separado en `android/`+`platform/android/` (compilación NDK no verificable en sandbox) |
| F2 | Análisis/extracción GTA Reversed | **Hecha** | `docs/gta67/extraction-map.md` (Tasks 634/658 con hooks, Events 161/178, taxonomías). Adaptados+testeados: `util/keygen` (CRC32, verificado vs zlib) y `util/gxt` (52 entradas UTF-8). 24/24 tests host en verde |
| F3 | Compatibilidad y recursos | **Hecha** | Lectores TGA/WAV/G67M/G67PAK + `ResourceManager` (caché) + `StreamingManager` (2 workers, eventos). Assets propios generados (`tools/gen_test_assets.py`, 80 KB). 30/30 tests host en verde |
| F4 | Motor gráfico (GLES3 + lógica verificable host) | **Hecha** | BRDF GGX CPU + 8 shaders GLSL ES 3.0 embebidos, luces (4+2), niebla, día/noche, cámara+frustum, partículas CPU, `Renderer` sobre `IGraphicsDevice` con culling y stats. 37/37 tests host en verde |
| F5 | Mundo y streaming | **Hecha** | Sectores 128 m, ciudad procedural determinista (splitmix64), ventana de carga Chebyshev sobre `StreamingManager`, hito async vía G67M real, render integrado con culling. 42/42 tests host en verde |
| F6 | Física y vehículos | **Hecha** | AABB (overlap/rayo/esfera), `Body` move&slide a 50 Hz determinista, `Vehicle` arcade (acel/freno/marcha atrás/giro/derrape/colisión), `World::gatherColliders`. 51/51 tests host en verde |
| F7 | IA | **Hecha** | `Ped` (Idle/Seek/Wander/Flee, determinista), `TrafficManager` (rutas cerradas + separación), `Wanted` (calor 0-140, niveles 0-6, evento, pool de 6 polis perseguidores). Fix física: resolución solo al entrar por la cara del eje. 57/57 tests host en verde |
| F8 | Misiones y gameplay | **Hecha** | `MissionManager` (6 tipos objetivo, límite, eventos), `Player` (a pie relativo-cámara + salto + entrar/salir con flanco), `Vehicle::collided`, `Game` (paso fijo 50 Hz, cámara seguidora, día/noche, contenido muestra: 2 misiones/2 coches/tráfico/peatones). 64/64 tests host en verde |
| F9 | Interfaz móvil | **Hecha** | Fuente 5x7 propia (48 glifos), `Hud` (lienzo CPU + 1 textura: estado/objetivo/velocidad/minimapa/controles táctiles), `Menu`, `Renderer` con texturas, HUD integrado en `Game`. 70/70 tests host en verde |
| F10 | Optimización (30 FPS objetivo) | **Hecha** | `setMaxDraws` (HUD exento), LOD por distancia (suelos exentos), HUD a 15 Hz + dirty, `perf-budget.md` (frame 0.024 ms CPU host, escena ref 39 draws/468 tris). 73/73 tests host en verde |
| F11 | Integración y lanzamiento experimental (APK ARM64) | **Hecha (corte experimental)** | `GlesDevice` EGL/GLES3 unlit (sintaxis OK vs stubs) + `android_main` con `Game`; demo headless guionizada OK (234 m, misión, $250, limpia); `android-build.md` + checklist. APK sin generar (sin SDK en sandbox). 73/73 + demo en verde |
| P1 | PBR en GPU (post-F11) | Hecha | HAL frame+material+modos, `uniform_pack.h` std140, `GlesDevice` dual lit-PBR/unlit con UBOs 0/1/2 y `Mat4f::inverse` testeada. Sintaxis GLES OK vs stubs + compilación NDK real en CI (`gta67-android`), cero warnings; 76/76 + demo. Ejecución en dispositivo aún sin verificar |
| P2 | Audio (post-F11) | Hecha | `audio::Mixer` + `encodeWAV` + `FileAudio` + `synth` + `Game::setAudioBackend` + `AaudioDevice` (PCM I16, mixer con mutex, reapertura ante error; sintaxis OK vs stubs + compilación NDK real en CI, enlaza `aaudio`). Demo guarda `gta67_demo.wav` real. Fix: `Player::speed()` en coche. 97/97 (35+62) + demo, cero warnings. Ejecución en dispositivo sin verificar; sin pausa de audio |
| CI | GitHub Actions (host + APK) | Hecha | `gta67-host` (cmake+ctest `-Werror`, 97 tests + demo WAV + stub-checks gles/aaudio) y `gta67-android` (JDK17+SDK34+NDK26.3+CMake3.22+Gradle8.10, `assembleDebug` real, APK 2.5 MB como artefacto). Report del build como comentario del commit |

## Bitácora

- 2026-11-30: inicio protocolo autónomo. F0 declarada completa pero sin artefactos
  en `arena/fbcf3ef9-gta-reversed` (solo 4 .md de investigación). Decisión: construir
  fundación mínima documentada en vez de detener el protocolo. Toolchain sandbox:
  g++ 12.2, cmake 4.4.5 + ninja (vía PyPI), sin JDK/Gradle/SDK Android.
