#include "gta67/actors/ped.h"

#include <cmath>

namespace gta67 {
namespace actors {

Ped::Ped(std::uint64_t seed) : rng_(seed ? seed : 1) {}

std::uint64_t Ped::rngNext() {
  std::uint64_t z = (rng_ += 0x9E3779B97F4A7C15ull);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
  return z ^ (z >> 31);
}

float Ped::rngRange(float lo, float hi) {
  return lo + (hi - lo) * ((rngNext() >> 11) * (1.0f / 9007199254740992.0f));
}

void Ped::spawn(const math::Vec3f& pos, float walkSpeed) {
  body_.pos = pos;
  body_.vel = {0, 0, 0};
  body_.onGround = false;
  speed_ = walkSpeed;
  state_ = PedState::Idle;
  timer_ = 0.0f;
}

void Ped::seek(const math::Vec3f& target, float arriveRadius) {
  target_ = target;
  arriveR_ = arriveRadius;
  state_ = PedState::Seek;
}

void Ped::wander() {
  state_ = PedState::Wander;
  timer_ = 0.0f;
}

void Ped::fleeFrom(const math::Vec3f& threat, float safeRadius) {
  threat_ = threat;
  safeR_ = safeRadius;
  state_ = PedState::Flee;
}

void Ped::stop() { state_ = PedState::Idle; }

void Ped::update(float dt, std::span<const phys::Aabb> colliders) {
  if (dt <= 0) return;
  math::Vec3f wish{0, 0, 0};
  const math::Vec3f p = body_.pos;

  switch (state_) {
    case PedState::Idle:
      break;
    case PedState::Seek: {
      const float dx = target_.x - p.x, dz = target_.z - p.z;
      const float dist = std::sqrt(dx * dx + dz * dz);
      if (dist <= arriveR_) {
        state_ = PedState::Idle;
      } else {
        const float slow = math::clampf(dist / 4.0f, 0.35f, 1.0f);
        wish = {dx / dist * speed_ * slow, 0.0f, dz / dist * speed_ * slow};
        heading_ = std::atan2(dx, dz);
      }
      break;
    }
    case PedState::Wander: {
      timer_ -= dt;
      if (timer_ <= 0) {
        heading_ += rngRange(-1.1f, 1.1f);  // ±63°
        timer_ = rngRange(1.0f, 3.0f);
      }
      wish = {std::sin(heading_) * speed_ * 0.6f, 0.0f, std::cos(heading_) * speed_ * 0.6f};
      break;
    }
    case PedState::Flee: {
      const float dx = p.x - threat_.x, dz = p.z - threat_.z;
      const float dist = std::sqrt(dx * dx + dz * dz);
      if (dist >= safeR_) {
        state_ = PedState::Wander;
        timer_ = 0.0f;
      } else if (dist > 1e-4f) {
        wish = {dx / dist * speed_ * 1.5f, 0.0f, dz / dist * speed_ * 1.5f};
        heading_ = std::atan2(dx, dz);
      } else {
        heading_ = rngRange(-math::kPi, math::kPi);
        wish = {std::sin(heading_) * speed_ * 1.5f, 0.0f,
                std::cos(heading_) * speed_ * 1.5f};
      }
      break;
    }
  }
  phys::stepBody(body_, wish, dt, colliders);
}

}  // namespace actors
}  // namespace gta67
