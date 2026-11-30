#include "gta67/core/entity.h"

namespace gta67 {

EntityId EntityManager::create() {
  std::uint32_t idx;
  if (!free_list_.empty()) {
    idx = free_list_.back();
    free_list_.pop_back();
  } else {
    idx = static_cast<std::uint32_t>(generations_.size());
    generations_.push_back(0);
    alive_.push_back(0);
  }
  std::uint8_t gen = generations_[idx];
  if (gen == 0) gen = 1;  // primer uso
  generations_[idx] = gen;
  alive_[idx] = 1;
  ++alive_count_;
  return (static_cast<EntityId>(gen) << 24) | idx;
}

void EntityManager::destroy(EntityId id) {
  if (!alive(id)) return;
  const std::uint32_t idx = indexOf(id);
  for (auto& kv : pools_) kv.second->erase(idx);
  alive_[idx] = 0;
  // Bumpea generación (salta el 0 reservado) para invalidar IDs viejos.
  std::uint8_t gen = static_cast<std::uint8_t>(generations_[idx] + 1);
  if (gen == 0) gen = 1;
  generations_[idx] = gen;
  free_list_.push_back(idx);
  --alive_count_;
}

bool EntityManager::alive(EntityId id) const {
  if (id == kInvalidEntity) return false;
  const std::uint32_t idx = indexOf(id);
  if (idx >= generations_.size()) return false;
  return alive_[idx] != 0 && generations_[idx] == genOf(id);
}

void EntityManager::eachAlive(const std::function<void(EntityId)>& fn) const {
  for (std::uint32_t i = 0; i < generations_.size(); ++i) {
    if (alive_[i]) fn((static_cast<EntityId>(generations_[i]) << 24) | i);
  }
}

}  // namespace gta67
