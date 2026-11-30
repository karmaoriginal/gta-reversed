# Presupuesto de rendimiento GTA67 (F10)

Objetivo: **30 FPS estables (33.3 ms/frame)** en Android ARM64 gama media,
a 720p, con el contenido de referencia (ciudad 3×3 sectores, tráfico,
peatones, HUD).

## 1. Presupuesto por frame (33.3 ms)

| Sistema              | Presupuesto | Notas                                    |
|----------------------|-------------|------------------------------------------|
| Simulación (1 paso)  | ≤ 4 ms      | física, IA, misiones a 50 Hz fijos       |
| Streaming (hilo)     | 0 ms (async)| workers fuera del hilo principal       |
| Sumisión CPU render  | ≤ 3 ms      | culling + batching + uniforms            |
| GPU                  | ≤ 20 ms     | dibujo real (solo medible en dispositivo)|
| HUD (15 Hz amort.)   | ≤ 1 ms      | lienzo CPU 480×270 + 1 subida            |
| Margen / sistema     | ≥ 5 ms      | GC, driver, thermal                       |

## 2. Presupuestos de recursos

| Recurso              | Tope        | Mecanismo                                |
|----------------------|-------------|------------------------------------------|
| Draw calls 3D/frame  | 300         | `Renderer::setMaxDraws` (HUD exento)     |
| Triángulos/frame     | 150 000     | LOD + distancia de render                |
| Luces                | 1 dir + 4 pt| `LightManager` (fijo por diseño)         |
| Partículas vivas     | 1024        | `ParticlePool::setMax`                   |
| Streaming RAM        | 64 MB       | `StreamingManager` (aviso al exceder)    |
| Descriptores/sector  | 3×3 por def.| `World::setLoadRadius` (máx 9×9)         |
| Distancia render     | 600 m       | `World::setRenderDistance` (suelos ex.)  |
| Subidas HUD          | 15 Hz       | throttle en `Game` + dirty flag          |

## 3. Mediciones host (2026-11-30, sandbox x86_64, `-O2`)

> Solo lado CPU con `NullGraphics` (valida spans, no dibuja): mide
> simulación + coste de sumisión, **no** GPU. Los números de GPU exigen
> dispositivo (ver F11).

- `Game::frame` medio (720 frames, 9 sectores, paseo activo): **0.024 ms**.
- Escena referencia 3.ª persona (9 sectores, 70 objetos):
  - distancia ∞: **39 draws, 468 tris**, 31 descartes por frustum.
  - distancia 150 m: **24 draws, 288 tris**, 22 LOD + 24 frustum.
- Subidas HUD en 720 frames a 60 FPS simulados: 158 (≈13 Hz, por debajo
  del tope de 15 Hz; el primer frame siempre dibuja).

Conclusión: el coste CPU de sim+sumisión está ~1000× por debajo del
presupuesto en host; el riesgo real es GPU en dispositivo (fill-rate y
shaders PBR), a validar en F11 con contadores de `DrawStats`.

## 4. Palancas si un dispositivo no llega

1. Bajar `setRenderDistance` (600 → 300 m) y `setMaxDraws` (300 → 150).
2. Reducir resolución (720p → 540p) y desactivar niebla Exp2 → lineal.
3. Congelar día/noche (`speed = 0`) y bajar partículas a 256.
4. Radio de carga 1 → 0 en interiores (no implementado en F10).
