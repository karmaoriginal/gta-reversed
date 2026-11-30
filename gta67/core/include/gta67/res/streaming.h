#pragma once

// Streaming asíncrono de recursos: cola + worker(s) std::thread, estados
// (Idle/Queued/Reading/Ready/Error; diseño inspirado en eChannelState del
// original), presupuesto de memoria y eventos al completar. `update()` se
// llama desde el hilo principal para entregar resultados.

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "gta67/core/event.h"
#include "gta67/res/resources.h"

namespace gta67 {
namespace res {

enum class StreamState : std::uint8_t { Idle, Queued, Reading, Ready, Error };

struct ResourceStreamed {
  std::uint32_t handle = 0;
  bool ok = false;
};

using StreamHandle = std::uint32_t;
constexpr StreamHandle kInvalidStream = 0;

class StreamingManager {
 public:
  StreamingManager(ResourceManager* res, EventBus* events, std::size_t budgetBytes,
                   int workers = 1);
  ~StreamingManager();
  StreamingManager(const StreamingManager&) = delete;
  StreamingManager& operator=(const StreamingManager&) = delete;

  StreamHandle request(ResType type, const std::string& name);
  StreamHandle requestTexture(const std::string& name) {
    return request(ResType::Texture, name);
  }
  StreamHandle requestMesh(const std::string& name) { return request(ResType::Mesh, name); }
  StreamHandle requestAudio(const std::string& name) { return request(ResType::Audio, name); }
  StreamHandle requestBytes(const std::string& name) { return request(ResType::Bytes, name); }

  StreamState state(StreamHandle h);
  std::shared_ptr<const Resource> get(StreamHandle h);  // válido si Ready
  void release(StreamHandle h);

  void update();  // entrega completados + emite eventos (hilo principal)
  void setBudget(std::size_t bytes);
  std::size_t usedBytes();
  std::size_t pendingCount();

 private:
  struct Entry {
    StreamHandle handle = 0;
    ResType type = ResType::Bytes;
    std::string name;
    StreamState state = StreamState::Idle;
    std::shared_ptr<const Resource> resource;
  };
  void workerLoop();
  void stopWorkers();

  ResourceManager* res_ = nullptr;
  EventBus* events_ = nullptr;
  std::size_t budget_ = 0;
  std::size_t used_ = 0;

  std::mutex mutex_;
  std::condition_variable cv_;
  std::vector<std::thread> workers_;
  std::queue<StreamHandle> queue_;
  std::unordered_map<StreamHandle, Entry> entries_;
  std::vector<ResourceStreamed> completed_;
  StreamHandle next_ = 1;
  bool stop_ = false;
};

}  // namespace res
}  // namespace gta67
