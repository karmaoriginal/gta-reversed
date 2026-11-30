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

  // Eje X.
  b.pos.x += b.vel.x * dt;
  for (const auto& c : colliders) {
    Aabb bb = b.bounds();
    if (!overlaps(bb, c)) continue;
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
