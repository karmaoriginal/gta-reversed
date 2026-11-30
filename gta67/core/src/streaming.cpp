#include "gta67/res/streaming.h"

#include "gta67/core/log.h"

namespace gta67 {
namespace res {

StreamingManager::StreamingManager(ResourceManager* res, EventBus* events,
                                   std::size_t budgetBytes, int workers)
    : res_(res), events_(events), budget_(budgetBytes) {
  if (workers < 1) workers = 1;
  for (int i = 0; i < workers; ++i) workers_.emplace_back([this] { workerLoop(); });
}

StreamingManager::~StreamingManager() { stopWorkers(); }

void StreamingManager::stopWorkers() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stop_ = true;
  }
  cv_.notify_all();
  for (auto& t : workers_)
    if (t.joinable()) t.join();
  workers_.clear();
}

StreamHandle StreamingManager::request(ResType type, const std::string& name) {
  std::lock_guard<std::mutex> lock(mutex_);
  const StreamHandle h = next_++;
  Entry e;
  e.handle = h;
  e.type = type;
  e.name = name;
  e.state = StreamState::Queued;
  entries_[h] = e;
  queue_.push(h);
  cv_.notify_one();
  return h;
}

StreamState StreamingManager::state(StreamHandle h) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = entries_.find(h);
  return it == entries_.end() ? StreamState::Idle : it->second.state;
}

std::shared_ptr<const Resource> StreamingManager::get(StreamHandle h) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = entries_.find(h);
  if (it == entries_.end() || it->second.state != StreamState::Ready) return nullptr;
  return it->second.resource;
}

void StreamingManager::release(StreamHandle h) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = entries_.find(h);
  if (it == entries_.end()) return;
  if (it->second.resource) {
    const std::size_t b = it->second.resource->byteSize();
    used_ = used_ > b ? used_ - b : 0;
  }
  entries_.erase(it);
}

void StreamingManager::update() {
  std::vector<ResourceStreamed> done;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    done.swap(completed_);
  }
  for (const auto& d : done) {
    if (events_) events_->enqueue(d);
  }
  if (events_) events_->dispatch();
}

void StreamingManager::setBudget(std::size_t bytes) {
  std::lock_guard<std::mutex> lock(mutex_);
  budget_ = bytes;
}

std::size_t StreamingManager::usedBytes() {
  std::lock_guard<std::mutex> lock(mutex_);
  return used_;
}

std::size_t StreamingManager::pendingCount() {
  std::lock_guard<std::mutex> lock(mutex_);
  return queue_.size();
}

void StreamingManager::workerLoop() {
  for (;;) {
    StreamHandle h = kInvalidStream;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      cv_.wait(lock, [&] { return stop_ || !queue_.empty(); });
      if (stop_) return;
      h = queue_.front();
      queue_.pop();
      const auto it = entries_.find(h);
      if (it == entries_.end()) continue;  // liberado antes de procesar
      it->second.state = StreamState::Reading;
    }
    // Carga fuera del lock (ResourceManager es thread-safe).
    Entry snapshot;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      const auto it = entries_.find(h);
      if (it == entries_.end()) continue;
      snapshot = it->second;
    }
    std::shared_ptr<const Resource> r;
    switch (snapshot.type) {
      case ResType::Texture:
        r = res_->loadTexture(snapshot.name);
        break;
      case ResType::Mesh:
        r = res_->loadMesh(snapshot.name);
        break;
      case ResType::Audio:
        r = res_->loadAudio(snapshot.name);
        break;
      case ResType::Bytes:
        r = res_->loadBytes(snapshot.name);
        break;
    }
    {
      std::lock_guard<std::mutex> lock(mutex_);
      const auto it = entries_.find(h);
      if (it == entries_.end()) continue;
      if (r) {
        // Presupuesto orientativo F3 (endurecido en F5): si excede, se marca
        // igual Ready pero se avisa (medición, no bloqueo).
        if (budget_ > 0 && used_ + r->byteSize() > budget_) {
          GTA67_LOG_WARN("streaming: over budget (%zu + %zu > %zu)", used_, r->byteSize(),
                         budget_);
        }
        it->second.resource = r;
        it->second.state = StreamState::Ready;
        used_ += r->byteSize();
        completed_.push_back({h, true});
      } else {
        it->second.state = StreamState::Error;
        completed_.push_back({h, false});
      }
    }
  }
}

}  // namespace res
}  // namespace gta67
