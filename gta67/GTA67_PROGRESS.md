# GTA67_PROGRESS.md — Tracker de fases F0–F11

> Fuente de verdad del avance. Se actualiza al cerrar cada fase. Sin resultados
> inventados: lo verificado dice cómo; lo bloqueado dice por qué.

| Fase | Alcance | Estado | Verificación |
|---|---|---|---|
| F0 | Fundación Android (declarada completa al inicio) | **AUSENTE → reconstruida mínimamente** | Ver `docs/F0_STATUS.md`. No existían artefactos en la rama; se creó base nueva documentada |
| F1 | gta67_core: módulos, entidades, eventos, reloj, config, log, HAL, tests | **Hecha** | 19/19 tests host en verde (ctest), 0 warnings GCC12 `-Wall -Wextra -Wpedantic`. Esqueleto Android separado en `android/`+`platform/android/` (compilación NDK no verificable en sandbox) |
| F2 | Análisis/extracción GTA Reversed | Pendiente | — |
| F3 | Compatibilidad y recursos | Pendiente | — |
| F4 | Motor gráfico (GLES3 + lógica verificable host) | Pendiente | — |
| F5 | Mundo y streaming | Pendiente | — |
| F6 | Física y vehículos | Pendiente | — |
| F7 | IA | Pendiente | — |
| F8 | Misiones y gameplay | Pendiente | — |
| F9 | Interfaz móvil | Pendiente | — |
| F10 | Optimización (30 FPS objetivo) | Pendiente | — |
| F11 | Integración y lanzamiento experimental (APK ARM64) | Pendiente | APK bloqueada en sandbox (sin SDK); ver F11 |

## Bitácora

- 2026-11-30: inicio protocolo autónomo. F0 declarada completa pero sin artefactos
  en `arena/fbcf3ef9-gta-reversed` (solo 4 .md de investigación). Decisión: construir
  fundación mínima documentada en vez de detener el protocolo. Toolchain sandbox:
  g++ 12.2, cmake 4.4.5 + ninja (vía PyPI), sin JDK/Gradle/SDK Android.
