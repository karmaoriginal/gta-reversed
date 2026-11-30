#pragma once

// Tráfico: coches siguiendo rutas cerradas (loops de waypoints XZ) con
// separación simple (frenan si otro va delante). Determinista.

#include <cstddef>
#include <vector>

#include "gta67/math/vec.h"
#include "gta67/phys/collide.h"
#include "gta67/phys/vehicle.h"

namespace gta67 {
namespace actors {

struct RouteCar {
  phys::Vehicle car;
  std::vector<math::Vec3f> route;
  std::size_t wp = 0;
  float cruise = 10.0f;  // m/s objetivo
};

class TrafficManager {
 public:
  void addCar(const math::Vec3f& pos, float heading, std::vector<math::Vec3f> routeLoop,
              float cruise = 10.0f);
  void update(float dt, std::span<const phys::Aabb> colliders);
  void clear();

  std::size_t count() const { return cars_.size(); }
  const RouteCar& car(std::size_t i) const { return cars_[i]; }

 private:
  std::vector<RouteCar> cars_;
};

}  // namespace actors
}  // namespace gta67
