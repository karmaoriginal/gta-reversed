#pragma once

// Colisiones geométricas: AABB solapamiento, rayo vs AABB (slab),
// esfera vs AABB con resolución (push-out). Todo axis-aligned: los
// edificios del mundo no rotan, igual que sus colisionadores.

#include <cmath>

#include "gta67/math/vec.h"

namespace gta67 {
namespace phys {

struct Aabb {
  math::Vec3f mn{0, 0, 0};
  math::Vec3f mx{0, 0, 0};
  math::Vec3f center() const { return (mn + mx) * 0.5f; }
  math::Vec3f extents() const { return (mx - mn) * 0.5f; }
};

inline bool overlaps(const Aabb& a, const Aabb& b) {
  return a.mn.x <= b.mx.x && a.mx.x >= b.mn.x && a.mn.y <= b.mx.y && a.mx.y >= b.mn.y &&
         a.mn.z <= b.mx.z && a.mx.z >= b.mn.z;
}

// Rayo vs AABB: devuelve t del impacto o -1 si no hay (tMax limita).
inline float rayHit(const Aabb& b, const math::Vec3f& origin, const math::Vec3f& dir,
                    float tMax) {
  float t0 = 0.0f, t1 = tMax;
  const float o[3] = {origin.x, origin.y, origin.z};
  const float d[3] = {dir.x, dir.y, dir.z};
  const float lo[3] = {b.mn.x, b.mn.y, b.mn.z};
  const float hi[3] = {b.mx.x, b.mx.y, b.mx.z};
  for (int i = 0; i < 3; ++i) {
    if (std::fabs(d[i]) < 1e-9f) {
      if (o[i] < lo[i] || o[i] > hi[i]) return -1.0f;
    } else {
      float ta = (lo[i] - o[i]) / d[i];
      float tb = (hi[i] - o[i]) / d[i];
      if (ta > tb) {
        const float t = ta;
        ta = tb;
        tb = t;
      }
      if (ta > t0) t0 = ta;
      if (tb < t1) t1 = tb;
      if (t0 > t1) return -1.0f;
    }
  }
  return t0;
}

inline math::Vec3f closestPoint(const Aabb& b, const math::Vec3f& p) {
  return {math::clampf(p.x, b.mn.x, b.mx.x), math::clampf(p.y, b.mn.y, b.mx.y),
          math::clampf(p.z, b.mn.z, b.mx.z)};
}

// Esfera vs AABB: si colisiona, empuja el centro fuera y devuelve true.
// `pushed` recibe el centro corregido.
inline bool sphereResolve(const Aabb& b, const math::Vec3f& center, float radius,
                          math::Vec3f& pushed) {
  const math::Vec3f c = closestPoint(b, center);
  math::Vec3f delta = center - c;
  const float distSq = math::dot(delta, delta);
  if (distSq >= radius * radius) {
    pushed = center;
    return false;
  }
  float dist = std::sqrt(distSq);
  if (dist < 1e-6f) {
    // Centro dentro de la caja: expulsa por la cara más cercana.
    const float dx = std::min(center.x - b.mn.x, b.mx.x - center.x);
    const float dy = std::min(center.y - b.mn.y, b.mx.y - center.y);
    const float dz = std::min(center.z - b.mn.z, b.mx.z - center.z);
    if (dx <= dy && dx <= dz) {
      pushed = {center.x - b.mn.x < b.mx.x - center.x ? b.mn.x - radius : b.mx.x + radius,
                center.y, center.z};
    } else if (dy <= dz) {
      pushed = {center.x,
                center.y - b.mn.y < b.mx.y - center.y ? b.mn.y - radius : b.mx.y + radius,
                center.z};
    } else {
      pushed = {center.x, center.y,
                center.z - b.mn.z < b.mx.z - center.z ? b.mn.z - radius : b.mx.z + radius};
    }
    return true;
  }
  const float push = (radius - dist) / dist;
  pushed = center + delta * push;
  return true;
}

}  // namespace phys
}  // namespace gta67
