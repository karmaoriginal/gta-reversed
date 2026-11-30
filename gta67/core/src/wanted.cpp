#include "gta67/actors/wanted.h"

#include <cmath>

namespace gta67 {
namespace actors {

Wanted::Wanted(EventBus* bus, std::uint64_t seed) : bus_(bus), rng_(seed ? seed : 7) {
  for (int i = 0; i < 6; ++i) cops_.emplace_back(1000u + static_cast<std::uint64_t>(i));
}

void Wanted::addHeat(float h) {
  if (h <= 0) return;
  heat_ += h;
  if (heat_ > 140.0f) heat_ = 140.0f;  // banda [120,140] => nivel 6
}

void Wanted::update(float dt, const math::Vec3f& playerPos, bool hidden,
                    std::span<const phys::Aabb> colliders) {
  if (dt <= 0) return;
  heat_ -= (hidden ? 4.0f : 1.0f) * dt;
  if (heat_ < 0) heat_ = 0;
  int lvl = static_cast<int>(heat_ / 20.0f);
  if (lvl > 6) lvl = 6;
  if (lvl != level_) {
    level_ = lvl;
    if (bus_) bus_->enqueue(WantedChanged{level_});
  }

  const std::size_t want = level_ == 0 ? 0 : static_cast<std::size_t>(level_ > 6 ? 6 : level_);
  // Activa polis nuevos en anillo alrededor del jugador (determinista).
  while (active_ < want) {
    rng_ = rng_ * 6364136223846793005ull + 1442695040888963407ull;
    const float ang = (rng_ >> 11) * (1.0f / 9007199254740992.0f) * 2.0f * math::kPi;
    const float r = 25.0f + static_cast<float>(active_ * 5);
    Ped& cop = cops_[active_];
    cop.spawn({playerPos.x + std::sin(ang) * r, 5.0f, playerPos.z + std::cos(ang) * r}, 4.5f);
    ++active_;
  }
  while (active_ > want) {
    --active_;
    cops_[active_].stop();
  }
  for (std::size_t i = 0; i < active_; ++i) {
    cops_[i].seek(playerPos, 2.0f);
    cops_[i].update(dt, colliders);
  }
  if (bus_) bus_->dispatch();
}

}  // namespace actors
}  // namespace gta67
