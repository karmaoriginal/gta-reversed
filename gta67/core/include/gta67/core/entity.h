#pragma once

// Gestor de entidades: IDs generacionales (índice 24 bits + generación 8 bits)
// y pools de componentes por tipo. Portable, sin RTTI aparte de type_index.

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include "gta67/math/vec.h"

namespace gta67 {

using EntityId = std::uint32_t;
constexpr EntityId kInvalidEntity = 0;

// Transformada básica común (posición + yaw + escala uniforme).
struct Transform {
  math::Vec3f position{};
  float yaw = 0.0f;  // radianes, giro sobre Y
  float scale = 1.0f;
};

class EntityManager {
 public:
  EntityManager() = default;
  EntityManager(const EntityManager&) = delete;
  EntityManager& operator=(const EntityManager&) = delete;

  EntityId create();
  void destroy(EntityId id);
  bool alive(EntityId id) const;
  std::size_t aliveCount() const { return alive_count_; }

  template <typename C, typename... Args>
  C& add(EntityId id, Args&&... args);

  template <typename C>
  C* get(EntityId id);
  template <typename C>
  const C* get(EntityId id) const;
  template <typename C>
  bool has(EntityId id) const;
  template <typename C>
  void remove(EntityId id);

  void eachAlive(const std::function<void(EntityId)>& fn) const;

 private:
  struct IPool {
    virtual ~IPool() = default;
    virtual void erase(std::uint32_t index) = 0;
  };
  template <typename C>
  struct Pool : IPool {
    std::vector<std::optional<C>> items;
    void erase(std::uint32_t index) override {
      if (index < items.size()) items[index].reset();
    }
  };
  template <typename C>
  Pool<C>& pool();
  template <typename C>
  const Pool<C>* pool() const;

  static std::uint32_t indexOf(EntityId id) { return id & 0x00FFFFFFu; }
  static std::uint32_t genOf(EntityId id) { return id >> 24; }

  std::unordered_map<std::type_index, std::unique_ptr<IPool>> pools_;
  std::vector<std::uint8_t> generations_;  // 0 = nunca usado
  std::vector<char> alive_;
  std::vector<std::uint32_t> free_list_;
  std::size_t alive_count_ = 0;
};

template <typename C>
EntityManager::Pool<C>& EntityManager::pool() {
  const std::type_index ti(typeid(C));
  const auto it = pools_.find(ti);
  if (it != pools_.end()) return *static_cast<Pool<C>*>(it->second.get());
  auto p = std::make_unique<Pool<C>>();
  auto* raw = p.get();
  pools_.emplace(ti, std::move(p));
  return *raw;
}

template <typename C>
const EntityManager::Pool<C>* EntityManager::pool() const {
  const auto it = pools_.find(std::type_index(typeid(C)));
  return it == pools_.end() ? nullptr : static_cast<const Pool<C>*>(it->second.get());
}

template <typename C, typename... Args>
C& EntityManager::add(EntityId id, Args&&... args) {
  auto& p = pool<C>();
  const std::uint32_t idx = indexOf(id);
  if (p.items.size() <= idx) p.items.resize(idx + 1);
  p.items[idx].emplace(std::forward<Args>(args)...);
  return *p.items[idx];
}

template <typename C>
C* EntityManager::get(EntityId id) {
  if (!alive(id)) return nullptr;
  auto& p = pool<C>();
  const std::uint32_t idx = indexOf(id);
  if (idx >= p.items.size() || !p.items[idx].has_value()) return nullptr;
  return &(*p.items[idx]);
}

template <typename C>
const C* EntityManager::get(EntityId id) const {
  if (!alive(id)) return nullptr;
  const Pool<C>* p = pool<C>();
  if (!p) return nullptr;
  const std::uint32_t idx = indexOf(id);
  if (idx >= p->items.size() || !p->items[idx].has_value()) return nullptr;
  return &(*p->items[idx]);
}

template <typename C>
bool EntityManager::has(EntityId id) const {
  return get<C>(id) != nullptr;
}

template <typename C>
void EntityManager::remove(EntityId id) {
  auto& p = pool<C>();
  p.erase(indexOf(id));
}

}  // namespace gta67
