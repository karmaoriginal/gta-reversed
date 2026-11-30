#include "gta67/gfx/particles.h"

namespace gta67 {
namespace gfx {

ParticlePool::ParticlePool(std::size_t max) : max_(max) { parts_.reserve(max < 1024 ? max : 1024); }

void ParticlePool::setMax(std::size_t max) {
  max_ = max;
  if (parts_.size() > max_) parts_.resize(max_);
}

void ParticlePool::clear() { parts_.clear(); }

bool ParticlePool::spawn(const math::Vec3f& pos, const math::Vec3f& vel, float life, float size,
                         std::uint32_t color) {
  if (parts_.size() >= max_ || life <= 0) return false;
  Particle p;
  p.position = pos;
  p.velocity = vel;
  p.life = p.maxLife = life;
  p.size = size;
  p.color = color;
  parts_.push_back(p);
  return true;
}

void ParticlePool::update(float dt, const math::Vec3f& gravity, float drag) {
  if (dt <= 0) return;
  const float dragF = 1.0f - math::clampf(drag, 0.0f, 10.0f) * dt;
  for (std::size_t i = 0; i < parts_.size();) {
    Particle& p = parts_[i];
    p.velocity = (p.velocity + gravity * dt) * (dragF > 0 ? dragF : 0);
    p.position = p.position + p.velocity * dt;
    p.life -= dt;
    if (p.life <= 0) {
      p = parts_.back();
      parts_.pop_back();
    } else {
      ++i;
    }
  }
}

}  // namespace gfx
}  // namespace gta67
