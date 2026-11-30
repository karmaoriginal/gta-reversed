#pragma once

// Empaquetado std140 de los uniform blocks de shaders.h (source-of-truth
// compartido entre el backend GLES y los tests host).
//
// Frame (256 B): viewProj[0] view[64] cameraPos[128] sunDir[144]
//   sunColor[160] ambient[176] fogColor[192] fogParams[208]
//   skyTop[224] skyBottom[240]. Matrices column-major (traspuestas).
// Points (208 B): 4 × {pos[48i] color[48i+16] range[48i+32]} + count[192].
// Object (112 B, por draw): uModel[0] (mat4) + uNormalMat[64] (mat3).

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "gta67/hal/hal.h"
#include "gta67/math/vec.h"

namespace gta67 {
namespace gfx {

constexpr std::size_t kFrameUboSize = 256;
constexpr std::size_t kPointsUboSize = 208;
constexpr std::size_t kObjectUboSize = 112;

namespace detail {
inline void writeVec3(std::uint8_t* o, const math::Vec3f& v) {
  std::memcpy(o, &v.x, 4);
  std::memcpy(o + 4, &v.y, 4);
  std::memcpy(o + 8, &v.z, 4);
  std::memset(o + 12, 0, 4);
}
// Row-major -> column-major.
inline void writeMat4T(std::uint8_t* o, const math::Mat4f& m) {
  for (int c = 0; c < 4; ++c)
    for (int r = 0; r < 4; ++r) std::memcpy(o + c * 16 + r * 4, &m.m[r * 4 + c], 4);
}
// 3x3 superior -> mat3 std140 (3 columnas vec4).
inline void writeMat3T(std::uint8_t* o, const math::Mat4f& m) {
  for (int c = 0; c < 3; ++c) {
    for (int r = 0; r < 3; ++r) std::memcpy(o + c * 16 + r * 4, &m.m[r * 4 + c], 4);
    std::memset(o + c * 16 + 12, 0, 4);
  }
}
}  // namespace detail

inline void packFrameUbo(const hal::FrameState& s, std::uint8_t out[kFrameUboSize]) {
  std::memset(out, 0, kFrameUboSize);
  detail::writeMat4T(out + 0, s.viewProj);
  detail::writeMat4T(out + 64, s.view);
  detail::writeVec3(out + 128, s.cameraPos);
  detail::writeVec3(out + 144, s.sunDir);
  detail::writeVec3(out + 160, s.sunColor);
  detail::writeVec3(out + 176, s.ambient);
  detail::writeVec3(out + 192, s.fogColor);
  std::memcpy(out + 208, &s.fogStart, 4);
  std::memcpy(out + 212, &s.fogEnd, 4);
  std::memcpy(out + 216, &s.fogDensity, 4);
  const float mode = static_cast<float>(s.fogMode);
  std::memcpy(out + 220, &mode, 4);
  detail::writeVec3(out + 224, s.skyTop);
  detail::writeVec3(out + 240, s.skyBottom);
}

inline void packPointsUbo(const hal::FrameState& s, std::uint8_t out[kPointsUboSize]) {
  std::memset(out, 0, kPointsUboSize);
  const int n = s.pointCount < 0 ? 0 : (s.pointCount > 4 ? 4 : s.pointCount);
  for (int i = 0; i < n; ++i) {
    detail::writeVec3(out + i * 48, s.points[i].pos);
    detail::writeVec3(out + i * 48 + 16, s.points[i].color);
    std::memcpy(out + i * 48 + 32, &s.points[i].range, 4);
  }
  const std::int32_t count = n;
  std::memcpy(out + 192, &count, 4);
}

inline void packObjectUbo(const math::Mat4f& model, std::uint8_t out[kObjectUboSize]) {
  std::memset(out, 0, kObjectUboSize);
  detail::writeMat4T(out + 0, model);
  detail::writeMat3T(out + 64, model);  // aprox: sin inverse-transpose
}

}  // namespace gfx
}  // namespace gta67
