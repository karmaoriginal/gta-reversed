#pragma once

// Jugador: a pie (Body + cámara relativa) o en vehículo.
// Enter/exit con flanco (pulsa, no mantén). Salto a pie.

#include <span>
#include <vector>

#include "gta67/hal/hal.h"
#include "gta67/math/vec.h"
#include "gta67/phys/body.h"
#include "gta67/phys/collide.h"
#include "gta67/phys/vehicle.h"

namespace gta67 {
namespace game {

enum class PlayerMode : std::uint8_t { Foot, Vehicle };

class Player {
 public:
  Player();

  void spawn(const math::Vec3f& pos);
  // camHeading: rumbo de la cámara (0 => +Z). `vehicles` pool conducible.
  void update(float dt, const hal::PadState& pad, float camHeading,
              std::span<const phys::Aabb> colliders, std::vector<phys::Vehicle>& vehicles);

  PlayerMode mode() const { return mode_; }
  math::Vec3f pos() const;
  float heading() const { return heading_; }
  float speed() const;
  int vehicleIndex() const { return vehicleIdx_; }
  const phys::Body& footBody() const { return body_; }

 private:
  phys::Body body_;
  PlayerMode mode_ = PlayerMode::Foot;
  float lastSpeed_ = 0.0f;  // a pie: |vel| XZ; en coche: Vehicle::speed()
  float heading_ = 0.0f;
  int vehicleIdx_ = -1;
  bool prevEnter_ = false;
};

}  // namespace game
}  // namespace gta67
