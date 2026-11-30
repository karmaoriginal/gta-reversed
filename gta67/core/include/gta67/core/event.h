#pragma once

// Bus de eventos tipado: emisión inmediata + cola diferida. Header-only.

#include <cstdint>
#include <functional>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace gta67 {

class EventBus {
 public:
  using HandlerId = std::uint64_t;

  EventBus() = default;
  EventBus(const EventBus&) = delete;
  EventBus& operator=(const EventBus&) = delete;

  template <typename E>
  HandlerId subscribe(std::function<void(const E&)> fn) {
    auto& h = handlers<E>();
    const HandlerId id = next_id_++;
    h.list.emplace_back(id, std::move(fn));
    return id;
  }

  void unsubscribe(HandlerId id) {
    for (auto& kv : map_) kv.second->remove(id);
  }

  // Emisión inmediata (copia la lista: seguro suscribir/desuscribir en handler).
  template <typename E>
  void emit(const E& e) {
    const auto it = map_.find(std::type_index(typeid(E)));
    if (it == map_.end()) return;
    auto* h = static_cast<Handlers<E>*>(it->second.get());
    const auto snapshot = h->list;
    for (const auto& [id, fn] : snapshot) {
      (void)id;
      fn(e);
    }
  }

  template <typename E>
  void enqueue(E e) {
    queue_.emplace_back([this, ev = std::move(e)]() { this->emit(ev); });
  }

  void dispatch() {
    std::vector<std::function<void()>> pending;
    pending.swap(queue_);
    for (auto& fn : pending) fn();
  }

  std::size_t queuedCount() const { return queue_.size(); }

 private:
  struct IHandlers {
    virtual ~IHandlers() = default;
    virtual void remove(HandlerId id) = 0;
  };
  template <typename E>
  struct Handlers : IHandlers {
    std::vector<std::pair<HandlerId, std::function<void(const E&)>>> list;
    void remove(HandlerId id) override {
      for (auto it = list.begin(); it != list.end(); ++it) {
        if (it->first == id) {
          list.erase(it);
          return;
        }
      }
    }
  };
  template <typename E>
  Handlers<E>& handlers() {
    const std::type_index ti(typeid(E));
    const auto it = map_.find(ti);
    if (it != map_.end()) return *static_cast<Handlers<E>*>(it->second.get());
    auto h = std::make_unique<Handlers<E>>();
    auto* p = h.get();
    map_.emplace(ti, std::move(h));
    return *p;
  }

  std::unordered_map<std::type_index, std::unique_ptr<IHandlers>> map_;
  std::vector<std::function<void()>> queue_;
  HandlerId next_id_ = 1;
};

}  // namespace gta67
