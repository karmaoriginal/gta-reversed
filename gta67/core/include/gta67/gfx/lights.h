#pragma once

// Luces con presupuesto móvil, niebla y ciclo día/noche (datos + matemática).
// Sin GPU: el backend aplica estos valores a los uniforms (ver shaders.h).

#include <cstddef>
#include <cstdint>
#include <vector>

#include "gta67/math/vec.h"

namespace gta67 {
namespace gfx {

constexpr std::size_t kMaxPointLights = 4;  // presupuesto móvil
constexpr std::size_t kMaxSpotLights = 2;

struct DirLight {
  math::Vec3f direction{0, -1, 0};  // hacia la escena (normalizado)
  math::Vec3f color{1, 1, 1};
  float intensity = 1.0f;
};

struct PointLight {
  math::Vec3f position{};
  math::Vec3f color{1, 1, 1};
  float intensity = 1.0f;
  float range = 20.0f;
};

struct SpotLight {
  math::Vec3f position{};
  math::Vec3f direction{0, -1, 0};
  math::Vec3f color{1, 1, 1};
  float intensity = 1.0f;
  float range = 25.0f;
  float innerCos = 0.9f, outerCos = 0.7f;  // conos (cosenos)
};

class LightManager {
 public:
  void setSun(const DirLight& sun) { sun_ = sun; }
  const DirLight& sun() const { return sun_; }
  void setAmbient(const math::Vec3f& a) { ambient_ = a; }
  const math::Vec3f& ambient() const { return ambient_; }

  bool addPoint(const PointLight& l);  // false si lleno
  bool addSpot(const SpotLight& l);
  void clear();
  const std::vector<PointLight>& points() const { return points_; }
  const std::vector<SpotLight>& spots() const { return spots_; }

 private:
  DirLight sun_;
  math::Vec3f ambient_{0.2f, 0.2f, 0.25f};
  std::vector<PointLight> points_;
  std::vector<SpotLight> spots_;
};

enum class FogMode : std::uint8_t { None, Linear, Exp2 };

struct Fog {
  FogMode mode = FogMode::Exp2;
  math::Vec3f color{0.6f, 0.7f, 0.8f};
  float density = 0.004f;  // Exp2
  float start = 50.0f, end = 400.0f;  // Linear
};

// Factor de niebla 0 (claro) .. 1 (niebla total) a distancia d.
inline float fogFactor(const Fog& fog, float dist) {
  if (dist < 0) dist = 0;
  switch (fog.mode) {
    case FogMode::None:
      return 0.0f;
    case FogMode::Linear: {
      if (fog.end <= fog.start) return 1.0f;
      return math::clampf((dist - fog.start) / (fog.end - fog.start), 0.0f, 1.0f);
    }
    case FogMode::Exp2: {
      const float x = dist * fog.density;
      return 1.0f - std::exp(-x * x);
    }
  }
  return 0.0f;
}

// ---- Ciclo día/noche ----
struct SkyState {
  float hour = 12.0f;  // 0..24
  DirLight sun;
  math::Vec3f ambient{0.2f, 0.2f, 0.25f};
  math::Vec3f skyTop{0.3f, 0.5f, 0.9f};
  math::Vec3f skyBottom{0.7f, 0.8f, 0.9f};
  float nightFactor = 0.0f;  // 0 día .. 1 noche
};

class DayNightCycle {
 public:
  // hoursPerSecond: velocidad del ciclo (0 = hora fija).
  void set(float hour, float hoursPerSecond = 0.0f);
  void update(float dtSec);
  const SkyState& state() const { return state_; }

 private:
  void recompute();
  SkyState state_;
  float speed_ = 0.0f;
};

}  // namespace gfx
}  // namespace gta67
