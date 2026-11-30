#include "gta67/phys/vehicle.h"

#include <cmath>

namespace gta67 {
namespace phys {

Vehicle::Vehicle(const VehicleParams& p) : params_(p) {}

math::Vec3f Vehicle::forward() const {
  return {std::sin(heading_), 0.0f, std::cos(heading_)};
}

void Vehicle::teleport(const math::Vec3f& p, float heading) {
  pos_ = p;
  pos_.y = 0.0f;
  heading_ = heading;
  speed_ = 0.0f;
}

void Vehicle::update(float dt, const VehicleInput& in, std::span<const Aabb> colliders) {
  if (dt <= 0) return;
  const float throttle = math::clampf(in.throttle, -1.0f, 1.0f);
  const float steer = math::clampf(in.steer, -1.0f, 1.0f);

  // Longitudinal.
  if (throttle > 0) {
    speed_ += params_.accel * throttle * dt;
  } else if (throttle < 0) {
    if (speed_ > 0.5f)
      speed_ += params_.brake * throttle * dt;  // frena (throttle<0)
    else
      speed_ += params_.accel * 0.6f * throttle * dt;  // marcha atrás
  }
  // Resistencia.
  speed_ -= speed_ * params_.drag * dt;
  const float roll = params_.rolling * (in.handbrake ? 4.0f : 1.0f) * dt;
  if (speed_ > 0)
    speed_ = std::max(0.0f, speed_ - roll);
  else
    speed_ = std::min(0.0f, speed_ + roll);
  speed_ = math::clampf(speed_, -params_.maxReverse, params_.maxSpeed);

  // Giro (proporcional a la velocidad, con tope; sin agarre parado).
  const float spdF = math::clampf(std::fabs(speed_) / 8.0f, 0.0f, 1.0f);
  const float dir = speed_ >= 0 ? 1.0f : -1.0f;
  const float grip = in.handbrake ? params_.handbrakeTurn : params_.gripTurn;
  heading_ += steer * params_.turnRate * grip * spdF * dir * dt;

  // Integración + colisión círculo vs AABB en planta.
  pos_ = pos_ + forward() * (speed_ * dt);
  pos_.y = 0.0f;
  collided_ = false;
  for (const auto& c : colliders) {
    if (c.mx.y < 0.2f) continue;  // ignora suelo/losas bajas
    const float cx = math::clampf(pos_.x, c.mn.x, c.mx.x);
    const float cz = math::clampf(pos_.z, c.mn.z, c.mx.z);
    const float dx = pos_.x - cx, dz = pos_.z - cz;
    const float d2 = dx * dx + dz * dz;
    if (d2 >= params_.radius * params_.radius) continue;
    float d = std::sqrt(d2);
    if (d < 1e-4f) {
      // Dentro: expulsa por el eje de menor penetración en planta.
      const float px = std::min(pos_.x - c.mn.x, c.mx.x - pos_.x);
      const float pz = std::min(pos_.z - c.mn.z, c.mx.z - pos_.z);
      if (px < pz)
        pos_.x = pos_.x - c.mn.x < c.mx.x - pos_.x ? c.mn.x - params_.radius
                                                  : c.mx.x + params_.radius;
      else
        pos_.z = pos_.z - c.mn.z < c.mx.z - pos_.z ? c.mn.z - params_.radius
                                                  : c.mx.z + params_.radius;
    } else {
      const float push = (params_.radius - d) / d;
      pos_.x += dx * push;
      pos_.z += dz * push;
    }
    speed_ *= 0.25f;  // choque: pierde el 75%
    collided_ = true;
    d = params_.radius;
  }
}

}  // namespace phys
}  // namespace gta67
