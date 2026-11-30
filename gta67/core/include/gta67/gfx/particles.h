#pragma once

// Partículas CPU: pool con swap-remove, integración semi-implícita Euler.
// Determinista (mismo dt => mismo resultado). El backend las dibuja como
// point sprites (ver shaders.h kParticle*).

#include <cstddef>
#include <cstdint>
#include <vector>

#include "gta67/math/vec.h"

namespace gta67 {
namespace gfx {

struct Particle {
  math::Vec3f position{};
  math::Vec3f velocity{};
  float life = 0.0f;     // restante (s)
  float maxLife = 1.0f;  // inicial (para alfa/tamaño)
  float size = 1.0f;
  std::uint32_t color = 0xFFFFFFFFu;  // RGBA8
};

class ParticlePool {
 public:
  explicit ParticlePool(std::size_t max = 1024);

  void setMax(std::size_t max);
  std::size_t alive() const { return parts_.size(); }
  std::size_t max() const { return max_; }
  void clear();

  // false si lleno.
  bool spawn(const math::Vec3f& pos, const math::Vec3f& vel, float life, float size,
             std::uint32_t color = 0xFFFFFFFFu);

  // Gravedad (p.ej. {0,-9.8,0}), drag lineal [0..).
  void update(float dt, const math::Vec3f& gravity, float drag = 0.0f);

  const std::vector<Particle>& particles() const { return parts_; }

 private:
  std::vector<Particle> parts_;
  std::size_t max_ = 1024;
};

}  // namespace gfx
}  // namespace gta67
