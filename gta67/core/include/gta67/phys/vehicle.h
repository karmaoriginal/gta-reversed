#pragma once

// Vehículo arcade (estilo bicicleta simplificada): posición XZ, rumbo,
// velocidad escalar. Colisión círculo vs AABB en planta + suelo y=0.
// Sin vuelcos ni suspensión en F6 (física creíble, no simulación).

#include <span>

#include "gta67/math/vec.h"
#include "gta67/phys/collide.h"

namespace gta67 {
namespace phys {

struct VehicleParams {
  float maxSpeed = 30.0f;      // m/s (~108 km/h)
  float maxReverse = 8.0f;
  float accel = 12.0f;         // m/s²
  float brake = 22.0f;
  float drag = 0.35f;          // 1/s proporcional
  float rolling = 1.2f;        // m/s² constante
  float turnRate = 2.0f;       // rad/s a velocidad media
  float gripTurn = 1.0f;       // multiplicador giro normal
  float handbrakeTurn = 1.7f;  // multiplicador con freno de mano
  float radius = 2.2f;         // colisión en planta
};

struct VehicleInput {
  float throttle = 0.0f;  // -1 (marcha atrás) .. 1
  float steer = 0.0f;     // -1 (izq) .. 1 (der)
  bool handbrake = false;
};

class Vehicle {
 public:
  explicit Vehicle(const VehicleParams& p = VehicleParams{});

  void update(float dt, const VehicleInput& in, std::span<const Aabb> colliders);

  const math::Vec3f& pos() const { return pos_; }
  float heading() const { return heading_; }
  float speed() const { return speed_; }
  math::Vec3f forward() const;
  // true si el último update() chocó (gameplay: calor, daños).
  bool collided() const { return collided_; }
  void teleport(const math::Vec3f& p, float heading);

 private:
  VehicleParams params_;
  math::Vec3f pos_{0, 0, 0};
  float heading_ = 0.0f;  // 0 => +Z, crece hacia +X
  float speed_ = 0.0f;
  bool collided_ = false;
};

}  // namespace phys
}  // namespace gta67
