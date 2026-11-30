#include "gta67/phys/body.h"

namespace gta67 {
namespace phys {

bool stepBody(Body& b, const math::Vec3f& wishVel, float dt,
              std::span<const Aabb> colliders, float gravity) {
  if (dt <= 0) return false;
  b.vel.x = wishVel.x;
  b.vel.z = wishVel.z;
  b.vel.y += gravity * dt;
  if (b.vel.y < -55.0f) b.vel.y = -55.0f;  // velocidad terminal

  bool contact = false;
  b.onGround = false;

  // Solo resuelve en un eje si el cuerpo ENTRÓ por una cara de ese eje
  // (antes del movimiento estaba separado en ese eje). Si ya estaba
  // dentro del intervalo (p.ej. caminando sobre el suelo en X), el
  // contacto pertenece a otro eje y resolver aquí teletransportaría.
  // Eje X.
  b.pos.x += b.vel.x * dt;
  for (const auto& c : colliders) {
    Aabb bb = b.bounds();
    if (!overlaps(bb, c)) continue;
    const float prevMn = bb.mn.x - b.vel.x * dt;
    const float prevMx = bb.mx.x - b.vel.x * dt;
    if (!(prevMx <= c.mn.x || prevMn >= c.mx.x)) continue;
    contact = true;
    if (b.vel.x > 0)
      b.pos.x = c.mn.x - b.half.x - 1e-4f;
    else if (b.vel.x < 0)
      b.pos.x = c.mx.x + b.half.x + 1e-4f;
    b.vel.x = 0;
  }
  // Eje Z.
  b.pos.z += b.vel.z * dt;
  for (const auto& c : colliders) {
    Aabb bb = b.bounds();
    if (!overlaps(bb, c)) continue;
    const float prevMn = bb.mn.z - b.vel.z * dt;
    const float prevMx = bb.mx.z - b.vel.z * dt;
    if (!(prevMx <= c.mn.z || prevMn >= c.mx.z)) continue;
    contact = true;
    if (b.vel.z > 0)
      b.pos.z = c.mn.z - b.half.z - 1e-4f;
    else if (b.vel.z < 0)
      b.pos.z = c.mx.z + b.half.z + 1e-4f;
    b.vel.z = 0;
  }
  // Eje Y.
  b.pos.y += b.vel.y * dt;
  for (const auto& c : colliders) {
    Aabb bb = b.bounds();
    if (!overlaps(bb, c)) continue;
    const float prevMn = bb.mn.y - b.vel.y * dt;
    const float prevMx = bb.mx.y - b.vel.y * dt;
    if (!(prevMx <= c.mn.y || prevMn >= c.mx.y)) continue;
    contact = true;
    if (b.vel.y <= 0) {
      b.pos.y = c.mx.y + b.half.y + 1e-4f;
      b.onGround = true;
    } else {
      b.pos.y = c.mn.y - b.half.y - 1e-4f;
    }
    b.vel.y = 0;
  }
  return contact;
}

}  // namespace phys
}  // namespace gta67
