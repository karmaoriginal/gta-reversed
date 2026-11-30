#pragma once

// Peatón: máquina de estados mínima (Idle/Seek/Wander/Flee) sobre Body.
// Determinista por semilla (el deambular usa RNG propio splitmix64).

#include <cstdint>
#include <span>

#include "gta67/math/vec.h"
#include "gta67/phys/body.h"
#include "gta67/phys/collide.h"

namespace gta67 {
namespace actors {

enum class PedState : std::uint8_t { Idle, Seek, Wander, Flee };

class Ped {
 public:
  explicit Ped(std::uint64_t seed = 1);

  void spawn(const math::Vec3f& pos, float walkSpeed = 2.0f);
  void seek(const math::Vec3f& target, float arriveRadius = 1.5f);
  void wander();
  void fleeFrom(const math::Vec3f& threat, float safeRadius = 15.0f);
  void stop();

  void update(float dt, std::span<const phys::Aabb> colliders);

  PedState state() const { return state_; }
  const math::Vec3f& pos() const { return body_.pos; }
  float heading() const { return heading_; }
  const phys::Body& body() const { return body_; }

 private:
  std::uint64_t rngNext();
  float rngRange(float lo, float hi);

  phys::Body body_;
  PedState state_ = PedState::Idle;
  float heading_ = 0.0f;
  float speed_ = 2.0f;
  math::Vec3f target_{0, 0, 0};
  float arriveR_ = 1.5f;
  math::Vec3f threat_{0, 0, 0};
  float safeR_ = 15.0f;
  float timer_ = 0.0f;
  std::uint64_t rng_ = 1;
};

}  // namespace actors
}  // namespace gta67
