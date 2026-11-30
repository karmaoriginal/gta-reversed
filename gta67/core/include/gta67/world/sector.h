#pragma once

// Sectores del mundo: rejilla uniforme XZ, coordenadas enteras, hash estable.
// Tamaño de sector 128 m (equilibrio draw-distance/memoria móvil).

#include <cstddef>
#include <cstdint>
#include <functional>

#include "gta67/math/vec.h"

namespace gta67 {
namespace world {

constexpr float kSectorSize = 128.0f;

struct SectorCoord {
  int x = 0;
  int z = 0;
  bool operator==(const SectorCoord& o) const { return x == o.x && z == o.z; }
  bool operator!=(const SectorCoord& o) const { return !(*this == o); }
};

struct SectorCoordHash {
  std::size_t operator()(const SectorCoord& c) const noexcept {
    // splitmix64 sobre la tupla (estable entre plataformas).
    std::uint64_t z = static_cast<std::uint64_t>(static_cast<std::uint32_t>(c.x)) << 32 |
                      static_cast<std::uint32_t>(c.z);
    z += 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return static_cast<std::size_t>(z ^ (z >> 31));
  }
};

inline SectorCoord sectorOf(const math::Vec3f& p, float size = kSectorSize) {
  SectorCoord c;
  c.x = static_cast<int>(std::floor(p.x / size));
  c.z = static_cast<int>(std::floor(p.z / size));
  return c;
}

// Esquina mínima (XZ) del sector en metros.
inline math::Vec3f sectorOrigin(SectorCoord c, float size = kSectorSize) {
  return {c.x * size, 0.0f, c.z * size};
}

// Distancia Chebyshev entre sectores (ventana cuadrada de carga).
inline int sectorChebyshev(SectorCoord a, SectorCoord b) {
  const int dx = a.x >= b.x ? a.x - b.x : b.x - a.x;
  const int dz = a.z >= b.z ? a.z - b.z : b.z - a.z;
  return dx > dz ? dx : dz;
}

}  // namespace world
}  // namespace gta67
