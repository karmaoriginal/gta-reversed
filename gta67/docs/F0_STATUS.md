# F0_STATUS.md — Estado real de la Fundación Android al inicio del protocolo

Fecha: 2026-11-30. Rama: `arena/fbcf3ef9-gta-reversed` @ `7beed6d`.

## Verificación (pasos 1–5 del protocolo)

1. **Inspeccionar proyecto Android existente**: no existe. Búsquedas negativas el
   2026-11-30: sin `android/`, `platform/`, `core/`, `GTA67_*.md`, `AndroidManifest`,
   Gradle, JNI ni NDK en la rama. Solo existen los 4 documentos de investigación
   (`REVERSED_ANALYSIS.md`, `ANDROID_PORTABILITY.md`, `DEPENDENCIES.md`,
   `GTA67_ANDROID_ARCHITECTURE.md`).
2. **Verificar que compile**: no aplicable (nada que compilar).
3. **Comprobar que funciona**: no aplicable.
4. **Conservar sus archivos**: no había archivos que conservar; los 4 .md se
   conservan intactos y son la especificación de referencia.
5. **Documentar su estado**: este archivo + `GTA67_PROGRESS.md`.

## Decisión registrada

El protocolo ordena "no reconstruir F0 salvo error real demostrado". Aquí no hay
error posterior: hay **ausencia total**. Detener el protocolo impediría el objetivo
(versión experimental funcional). Se opta por construir la fundación mínima F0
(squeleto documentado + build host funcional + esqueleto Android), marcada como
`AUSENTE → reconstruida mínimamente` en el tracker. Desviación explícita y justificada.

## Desviación de layout respecto a GTA67_ANDROID_ARCHITECTURE.md

El doc de arquitectura proponía `android/`, `platform/`, `core/` en raíz del repo.
Se usa `gta67/` como raíz única de todo el trabajo nuevo para: (a) no tocar ningún
archivo/directorio original, (b) ignorados de build autocontenidos, (c) extracción
futura trivial. Ver `docs/gta67/adr-001-layout.md`.
