#include "gta67/actors/traffic.h"

#include <cmath>

namespace gta67 {
namespace actors {
namespace {
float wrapAngle(float a) {
  while (a > math::kPi) a -= 2.0f * math::kPi;
  while (a < -math::kPi) a += 2.0f * math::kPi;
  return a;
}
}  // namespace

void TrafficManager::addCar(const math::Vec3f& pos, float heading,
                            std::vector<math::Vec3f> routeLoop, float cruise) {
  if (routeLoop.empty()) return;
  RouteCar c;
  c.car.teleport(pos, heading);
  c.route = std::move(routeLoop);
  c.cruise = cruise;
  cars_.push_back(std::move(c));
}

void TrafficManager::clear() { cars_.clear(); }

void TrafficManager::update(float dt, std::span<const phys::Aabb> colliders) {
  for (std::size_t i = 0; i < cars_.size(); ++i) {
    RouteCar& c = cars_[i];
    const math::Vec3f target = c.route[c.wp];
    const math::Vec3f p = c.car.pos();
    const float dx = target.x - p.x, dz = target.z - p.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist < 4.0f) {
      c.wp = (c.wp + 1) % c.route.size();
      continue;  // este paso solo avanza el índice (estable)
    }
    const float desired = std::atan2(dx, dz);
    const float diff = wrapAngle(desired - c.car.heading());
    phys::VehicleInput in;
    in.steer = math::clampf(diff * 1.6f, -1.0f, 1.0f);
    // Separación: frena si otro coche va delante y cerca.
    bool blocked = false;
    const math::Vec3f fwd = c.car.forward();
    for (std::size_t j = 0; j < cars_.size(); ++j) {
      if (j == i) continue;
      const math::Vec3f rel = cars_[j].car.pos() - p;
      const float ahead = rel.x * fwd.x + rel.z * fwd.z;
      const float lat = std::fabs(-rel.x * fwd.z + rel.z * fwd.x);
      if (ahead > 0 && ahead < 9.0f && lat < 3.0f) {
        blocked = true;
        break;
      }
    }
    if (blocked) {
      in.throttle = c.car.speed() > 1.0f ? -0.6f : 0.0f;
    } else if (c.car.speed() < c.cruise) {
      in.throttle = dist < 8.0f ? 0.35f : 0.8f;
    } else {
      in.throttle = 0.0f;
    }
    // En giros cerrados, reduce gas.
    if (std::fabs(diff) > 1.2f && in.throttle > 0) in.throttle = 0.2f;
    c.car.update(dt, in, colliders);
  }
}

}  // namespace actors
}  // namespace gta67
