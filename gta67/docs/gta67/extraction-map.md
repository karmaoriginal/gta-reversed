# Mapa de extracción F2 — GTA Reversed @7beed6d → GTA67

Método: inspección de headers clave + conteos por directorio (2026-11-30).
Clases: ✅ reutilizable (lógica portable) · 🔶 adaptable (lógica valiosa, desacople
necesario) · ❌ bloqueado (reescribir contra HAL/plataforma nueva).

## 1. Lo examinado (evidencia)

| Sistema | Archivos | Acoplamiento medido | Lectura |
|---|---|---|---|
| Tasks/ | 658 | 43 ficheros con `StaticRef/plugin/Win/DX`, pero **634 con `InjectHooks`** + VMT exportadas + VALIDATE | Headers limpios; cada Task engancha dirección, exporta vtable x86 y opera sobre `CPed` (que arrastra Physical→Entity→audio AE→anim). Lógica IA portable en principio |
| Events/ | 178 | 3 directos, **161 con hooks** | Igual patrón: taxonomía + lógica adaptable, envoltorio no |
| Scripts/ (SCM) | 51 | 35 directos | `RunningScript.h` incluye `Ped.h`+`TheScripts.h`; opcodes (`COMMAND_*`, ~5694 menciones) mezclan lógica con tipos del exe |
| World/Streaming | raíz | `StaticRef` masivo (127 headers raíz), `CdStream` overlapped Win32, sectores/sectores-repetidos | Política (sectores 120×120, colas request/loaded, `eChannelState` IDLE/READING/STARTED/ERR, rangos `RESOURCE_ID_*`) adaptable; IO bloqueado |
| Física (Entity/Collision) | 61+38 | 31+8 directos; `CPhysical.h` → Entity/ColPoint/Quaternion/Shadow/EntryInfo | Matemática portable; integración con pools/sectores/RW bloqueada |
| Población (Population/PopCycle/CarCtrl) | raíz | `StaticRef` + llamadas a streaming/entidades | Reglas de spawn/densidad adaptables; spawn real depende de streaming+pools |
| Animación | 25 | 2 directos | `AnimBlend*`/IFP/HAnim: estructuras+interpolación adaptables; skinning RW/D3D bloqueado |
| Fx | 120 | 12 directos | Emisores/partículas: simulación adaptable; render RW bloqueado |
| Audio AE* | 117 | DSound/MF/WMA estructurales | Entidades/managers/track-logic adaptables; backend+decoders Win bloqueados |
| Core/ (Vector/Matrix/Pool…) | 41 | 7 directos | Mayoritariamente portable; GTA67 ya trae math propio (no se copia) |
| Pools/ | 19 | 0 directos | Diseño portable (ya inspiró `EntityManager` generacional F1) |
| Text/GXT | 8 | 1 directo | ** portable**: `GxtChar` 8-bit + tabla UTF-8 → adaptado en F2 |
| KeyGen | 2 | 0 (solo hooks en .cpp) | ** portable**: CRC-32-IEEE puro → adaptado en F2 |
| Timer | 2 | `StaticRef` en estado | Constantes 50 Hz adaptadas (GameClock F1); estado global desechado |
| Render (RW/Pipelines/PostFX/Sombras) | ~100 | D3D9 total | ❌ reescribir (shim GLES3 en F4) |
| Plataforma (app/oswrapper/CdStream/FileMgr/VideoPlayer) | ~60 | Win32/COM total | ❌ reescribir (HAL hecha F1) |
| Frontend/menús | 8+ | mezcla | Flujo adaptable; render/input bloqueados (F9) |

## 2. Taxonomías aprovechables (datos, no código)

- `eTaskType.h` (~800 menciones TASK_*): catálogo de comportamientos IA (referencia F7).
- `eScriptCommands.h` (~5694 COMMAND_*): opcodes SCM incl. extras III/VC (referencia F8).
- `eCrimeType.h`/`eWantedLevel.h` + `CCrime::FindImmediateDetectionRange` + `CWanted`
  (máx 6 estrellas, caos 9200): reglas wanted (referencia F7).
- `eModelID.h`, `eWeaponType.h`, `ePedType/State`, clima/hora: enums de dominio (F5–F8).
- `TIME CYCLE`/clima/día-noche: parámetros (F4/F5). Timestep 50 Hz (ya en F1).

## 3. Componentes adaptados en F2 (con tests)

1. `core/include/gta67/util/keygen.h` — Origen `source/game_sa/Core/KeyGen.h@7beed6d`
   (CRC-32-IEEE, init `0xFFFFFFFF`, sin xor final; `GetKey/Append/Uppercase`).
   Verificado contra implementación independiente (`tools/check_keygen.py`, zlib).
2. `core/include/gta67/util/gxt.h` — Origen `source/game_sa/GxtChar.{h,cpp}@7beed6d`
   (GXT 8-bit + tabla 52 entradas → UTF-8). Adaptación: API segura (sin buffers
   estáticos ni `NOTSA_UNREACHABLE`; bytes inválidos → `false`).
3. (F1) `GameClock` 50 Hz ← `CTimer::TIMESTEP_PER_SECOND`; `EntityManager`
   generacional inspirado en `Pools/`; estados de streaming reservados para F5.

## 4. Incompatibilidades documentadas (resumen; detalle en ../../DEPENDENCIES.md)

- Direcciones absolutas/VMT/`__thiscall`/VALIDATE x86: impiden reutilización
  directa de Tasks/Events/Entity/World (634+161 ficheros con hooks).
- `CPed`/`CEntity`/`CPhysical` arrastran audio AE, anim RW, sombras, RW types:
  la IA no se extrae sin re-homing a `gta67::EntityManager` + componentes propios.
- `CdStream` overlapped + `CFileMgr` Win32 + rutas `\` + `MAX_PATH`: IO rehecho (HAL F1).
- DSound/MF/WMA/DShow/D3D/DInput: backends rehechos (F3/F4). OpenAL del repo:
  inerte (sin paquete/link/headers) — no se usa.
- `long`/punteros LP64, `VALIDATE_*`, uniones con punteros: revalidar todo lo
  binario portado (DFF/TXD/COL/IFP en F3/F5; GXT�ားအ8-bit no afectado).

## 5. Decisión F2

No se copian Tasks/Events/World/Physics tal cual: se reimplementan sobre
`gta67_core` usando el original como **especificación** (taxonomías, máquinas de
estados, constantes). Solo se adaptan piezas 100% independientes (keygen, gxt,
constantes), cada una con `Origen:` + tests.
