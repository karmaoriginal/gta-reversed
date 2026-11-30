#pragma once

// Materiales PBR + matemática BRDF (Cook-Torrance/GGX) en CPU.
// El shader GLES (shaders.h) implementa la misma formulación en GPU.

#include "gta67/math/vec.h"

namespace gta67 {
namespace gfx {

struct Material {
  math::Vec4f albedo{1, 1, 1, 1};  // rgb + alfa
  float metallic = 0.0f;           // 0 dieléctrico .. 1 metal
  float roughness = 0.8f;          // 0 espejo .. 1 difuso
  math::Vec3f emissive{0, 0, 0};
  bool transparent = false;
  bool unlit = false;  // salta iluminación (HUD/sky/debug)
};

// NDF GGX/Trowbridge-Reitz. NdotH en [0,1].
inline float dGgx(float ndotH, float roughness) {
  const float r = math::clampf(roughness, 0.0f, 1.0f);
  const float a = r * r;
  const float a2 = a * a;
  const float n2 = math::clampf(ndotH, 0.0f, 1.0f);
  const float denom = (n2 * n2 * (a2 - 1.0f) + 1.0f);
  return a2 / (math::kPi * denom * denom + 1e-7f);
}

// Fresnel Schlick (escalar). f0 = reflectancia base (0.04 dieléctricos).
inline float fSchlick(float f0, float vdotH) {
  const float v = math::clampf(vdotH, 0.0f, 1.0f);
  const float m = 1.0f - v;
  const float m5 = m * m * m * m * m;
  return f0 + (1.0f - f0) * m5;
}

namespace detail {
inline float gSchlickGgx(float ndot, float k) {
  const float n = math::clampf(ndot, 0.0f, 1.0f);
  return n / (n * (1.0f - k) + k + 1e-7f);
}
}  // namespace detail

// Geometría Smith (Schlick-GGX correlacionada aprox).
inline float gSmith(float ndotV, float ndotL, float roughness) {
  const float r = math::clampf(roughness, 0.0f, 1.0f);
  const float k = (r + 1.0f) * (r + 1.0f) / 8.0f;
  return detail::gSchlickGgx(ndotV, k) * detail::gSchlickGgx(ndotL, k);
}

// BRDF especular Cook-Torrance completa (sin dividir por spotlight/PI extra).
inline float brdfSpecular(float ndotH, float ndotV, float ndotL, float vdotH,
                          float roughness, float f0) {
  const float D = dGgx(ndotH, roughness);
  const float F = fSchlick(f0, vdotH);
  const float G = gSmith(ndotV, ndotL, roughness);
  const float denom = 4.0f * math::clampf(ndotV, 0.0f, 1.0f) *
                          math::clampf(ndotL, 0.0f, 1.0f) +
                      1e-5f;
  return (D * F * G) / denom;
}

}  // namespace gfx
}  // namespace gta67
