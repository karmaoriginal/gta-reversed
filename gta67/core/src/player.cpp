#include "gta67/game/player.h"

#include <cmath>

namespace gta67 {
namespace game {

Player::Player() { body_.half = {0.4f, 0.9f, 0.4f}; }

void Player::spawn(const math::Vec3f& pos) {
  body_.pos = pos;
  body_.vel = {0, 0, 0};
  body_.onGround = false;
  mode_ = PlayerMode::Foot;
  vehicleIdx_ = -1;
  heading_ = 0.0f;
  prevEnter_ = false;
}

math::Vec3f Player::pos() const { return body_.pos; }

float Player::speed() const { return lastSpeed_; }

void Player::update(float dt, const hal::PadState& pad, float camHeading,
                    std::span<const phys::Aabb> colliders,
                    std::vector<phys::Vehicle>& vehicles) {
  if (dt <= 0) return;
  const bool enterPressed = pad.enterExit && !prevEnter_;
  prevEnter_ = pad.enterExit;

  if (mode_ == PlayerMode::Foot) {
    // Movimiento relativo a cámara: stick arriba (-Y) = avanzar.
    // Derecha de pantalla = f x up = (-fz, 0, +fx) (lookAt usa s=cross(f,up)).
    const float fx = std::sin(camHeading), fz = std::cos(camHeading);
    const float rx = -fz, rz = fx;
    const float mag = std::sqrt(pad.leftX * pad.leftX + pad.leftY * pad.leftY);
    math::Vec3f wish{0, 0, 0};
    if (mag > 0.15f) {
      const float run = pad.sprint ? 5.0f : 2.5f;
      const float nx = pad.leftX / (mag > 1 ? mag : 1);
      const float ny = pad.leftY / (mag > 1 ? mag : 1);
      wish = {(fx * -ny + rx * nx) * run, 0.0f, (fz * -ny + rz * nx) * run};
      heading_ = std::atan2(wish.x, wish.z);
    }
    phys::stepBody(body_, wish, dt, colliders);
    lastSpeed_ = std::sqrt(body_.vel.x * body_.vel.x + body_.vel.z * body_.vel.z);
    if (pad.jump && body_.onGround) {
      body_.vel.y = 8.0f;
      body_.onGround = false;
    }
    if (enterPressed) {
      // Sube al vehículo más cercano (radio 3.5 m).
      int best = -1;
      float bestD = 3.5f;
      for (std::size_t i = 0; i < vehicles.size(); ++i) {
        const float dx = vehicles[i].pos().x - body_.pos.x;
        const float dz = vehicles[i].pos().z - body_.pos.z;
        const float d = std::sqrt(dx * dx + dz * dz);
        if (d < bestD) {
          bestD = d;
          best = static_cast<int>(i);
        }
      }
      if (best >= 0) {
        mode_ = PlayerMode::Vehicle;
        vehicleIdx_ = best;
        body_.vel = {0, 0, 0};
      }
    }
  } else {
    // En vehículo: stick izq = gas/giro.
    if (vehicleIdx_ < 0 || vehicleIdx_ >= static_cast<int>(vehicles.size())) {
      mode_ = PlayerMode::Foot;
      vehicleIdx_ = -1;
      return;
    }
    phys::Vehicle& v = vehicles[static_cast<std::size_t>(vehicleIdx_)];
    phys::VehicleInput in;
    in.throttle = math::clampf(-pad.leftY, -1.0f, 1.0f);
    // Steer>0 aumenta el heading, que gira hacia la IZQUIERDA de pantalla
    // (forward=(sin h, cos h), derecha=(-cos h, +sin h)): se niega para que
    // stick-derecha = girar a la derecha. La física (Vehicle) no cambia.
    in.steer = math::clampf(-pad.leftX, -1.0f, 1.0f);
    in.handbrake = pad.handbrake;
    v.update(dt, in, colliders);
    heading_ = v.heading();
    lastSpeed_ = std::fabs(v.speed());
    body_.pos = v.pos() + math::Vec3f{0.0f, 0.9f, 0.0f};
    body_.vel = {0, 0, 0};
    if (enterPressed) {
      mode_ = PlayerMode::Foot;
      // Baja por la izquierda del coche.
      const float lx = std::cos(v.heading()), lz = -std::sin(v.heading());
      body_.pos = v.pos() + math::Vec3f{lx * 2.5f, 1.0f, lz * 2.5f};
      body_.vel = {0, 0, 0};
      vehicleIdx_ = -1;
    }
  }
}

}  // namespace game
}  // namespace gta67
