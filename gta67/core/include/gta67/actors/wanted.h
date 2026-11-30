#pragma once

// Sistema de búsqueda: calor 0..140, niveles 0..6 (umbrales cada 20),
// decaimiento (más rápido oculto), evento al cambiar y pool de polis
// (Peds que persiguen al jugador mientras haya nivel).

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "gta67/actors/ped.h"
#include "gta67/core/event.h"
#include "gta67/math/vec.h"
#include "gta67/phys/collide.h"

namespace gta67 {
namespace actors {

struct WantedChanged {
  int level = 0;
};

class Wanted {
 public:
  explicit Wanted(EventBus* bus, std::uint64_t seed = 7);

  void addHeat(float h);  // delito: suma calor (tope 120)
  void update(float dt, const math::Vec3f& playerPos, bool hidden,
              std::span<const phys::Aabb> colliders);

  int level() const { return level_; }
  float heat() const { return heat_; }
  std::size_t activeCops() const { return active_; }
  const Ped& cop(std::size_t i) const { return cops_[i]; }

 private:
  EventBus* bus_ = nullptr;
  float heat_ = 0.0f;
  int level_ = 0;
  std::vector<Ped> cops_;
  std::size_t active_ = 0;
  std::uint64_t rng_ = 7;
};

}  // namespace actors
}  // namespace gta67
