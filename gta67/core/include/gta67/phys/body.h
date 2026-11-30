#pragma once

// Cuerpo dinámico caja + integración a paso fijo con move&slide por ejes.
// Sirve de controlador de personaje (el actor decide la velocidad XZ;
// la física aplica gravedad y resuelve contactos).

#include <span>
#include <vector>

#include "gta67/math/vec.h"
#include "gta67/phys/collide.h"

namespace gta67 {
namespace phys {

constexpr float kGravity = -20.0f;  // arcade, un poco más que 9.8
constexpr float kFixedDt = 1.0f / 50.0f;

struct Body {
  math::Vec3f pos{0, 0, 0};  // centro
  math::Vec3f vel{0, 0, 0};
  math::Vec3f half{0.4f, 0.9f, 0.4f};  // semiextensión (humano ~1.8 m)
  bool onGround = false;

  Aabb bounds() const { return {pos - half, pos + half}; }
};

// Un paso: gravedad + mover por ejes resolviendo contra colisionadores.
// `wishVel` = velocidad horizontal deseada (la impone el actor).
// Devuelve true si hubo contacto este paso.
bool stepBody(Body& b, const math::Vec3f& wishVel, float dt,
              std::span<const Aabb> colliders, float gravity = kGravity);

// Utilidad: avanza N pasos fijos (determinista).
inline void stepFixed(Body& b, const math::Vec3f& wishVel, int steps,
                      std::span<const Aabb> colliders) {
  for (int i = 0; i < steps; ++i) stepBody(b, wishVel, kFixedDt, colliders);
}

}  // namespace phys
}  // namespace gta67
