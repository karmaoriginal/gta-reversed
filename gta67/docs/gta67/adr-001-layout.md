# ADR-001 — Raíz `gta67/` para todo el trabajo nuevo

- Estado: aceptado (2026-11-30).
- Contexto: `GTA67_ANDROID_ARCHITECTURE.md` §2 proponía `android/`, `platform/`,
  `core/`, `docs/gta67/` en la raíz del repo gta-reversed.
- Decisión: todo el código/documentación GTA67 vive bajo `gta67/` (raíz única).
- Motivos: cero riesgo de colisión con archivos originales; `.gitignore` propio;
  `git status` limpio y separable; build dirs autocontenidos; futuro `git subtree`
  o copia directa trivial.
- Consecuencias: las rutas del doc de arquitectura se leen con prefijo `gta67/`.
  Toolchain/conan Android también bajo `gta67/` (no en `cmake/` ni `conan/` originales).
