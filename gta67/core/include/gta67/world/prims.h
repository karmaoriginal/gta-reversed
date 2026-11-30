#pragma once

// Primitivas procedurales (cajas) para ciudad/props. Base en y=0.

#include "gta67/res/formats.h"

namespace gta67 {
namespace world {

// Caja w×h×d centrada en XZ, base y=0. 24 vértices, 36 índices.
inline res::MeshData makeBoxMesh(float w, float h, float d) {
  res::MeshData m;
  m.positions.reserve(72);
  m.normals.reserve(72);
  m.uvs.reserve(48);
  m.indices.reserve(36);
  const float x0 = -w * 0.5f, x1 = w * 0.5f;
  const float z0 = -d * 0.5f, z1 = d * 0.5f;
  struct Face {
    float nx, ny, nz;
    float c[4][3];
  };
  const Face faces[6] = {
      {1, 0, 0, {{x1, 0, z0}, {x1, 0, z1}, {x1, h, z1}, {x1, h, z0}}},
      {-1, 0, 0, {{x0, 0, z1}, {x0, 0, z0}, {x0, h, z0}, {x0, h, z1}}},
      {0, 1, 0, {{x0, h, z0}, {x1, h, z0}, {x1, h, z1}, {x0, h, z1}}},
      {0, -1, 0, {{x0, 0, z1}, {x1, 0, z1}, {x1, 0, z0}, {x0, 0, z0}}},
      {0, 0, 1, {{x0, 0, z1}, {x1, 0, z1}, {x1, h, z1}, {x0, h, z1}}},
      {0, 0, -1, {{x1, 0, z0}, {x0, 0, z0}, {x0, h, z0}, {x1, h, z0}}},
  };
  const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
  for (const auto& f : faces) {
    const std::uint32_t base = static_cast<std::uint32_t>(m.positions.size() / 3);
    for (int k = 0; k < 4; ++k) {
      m.positions.push_back(f.c[k][0]);
      m.positions.push_back(f.c[k][1]);
      m.positions.push_back(f.c[k][2]);
      m.normals.push_back(f.nx);
      m.normals.push_back(f.ny);
      m.normals.push_back(f.nz);
      m.uvs.push_back(uv[k][0]);
      m.uvs.push_back(uv[k][1]);
    }
    m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  }
  return m;
}

}  // namespace world
}  // namespace gta67
