#include "gta67/res/resources.h"

#include "gta67/core/log.h"
#include "gta67/util/keygen.h"

namespace gta67 {
namespace res {

std::size_t Resource::byteSize() const {
  switch (type) {
    case ResType::Texture:
      return image.px.size();
    case ResType::Mesh:
      return (mesh.positions.size() + mesh.normals.size() + mesh.uvs.size()) * 4 +
             mesh.indices.size() * 4;
    case ResType::Audio:
      return audio.samples.size() * 2;
    case ResType::Bytes:
      return bytes.size();
  }
  return bytes.size();
}

ResourceManager::ResourceManager(hal::IFileSystem* fs) : fs_(fs) {}

void ResourceManager::setPackage(PakReader* pak) {
  std::lock_guard<std::mutex> lock(mutex_);
  pak_ = pak;
}

bool ResourceManager::readAll(const std::string& name, std::vector<std::uint8_t>& out) {
  if (pak_) {
    const int idx = pak_->find(name);
    if (idx >= 0 && pak_->readFile(idx, out)) return true;
  }
  if (!fs_) return false;
  auto s = fs_->openAsset(name);
  if (!s) return false;
  const std::size_t n = s->size();
  if (n > 256u * 1024u * 1024u) return false;
  out.resize(n);
  s->seek(0);
  return n == 0 || s->read(out.data(), n) == n;
}

std::shared_ptr<const Resource> ResourceManager::cached(const std::string& name, ResType want) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = cache_.find(name);
  if (it != cache_.end() && it->second->type == want) return it->second;
  return nullptr;
}

std::shared_ptr<const Resource> ResourceManager::loadTexture(const std::string& name) {
  if (auto c = cached(name, ResType::Texture)) return c;
  std::vector<std::uint8_t> raw;
  std::string err;
  ImageRGBA img;
  if (!readAll(name, raw) || !decodeTGA(raw, img, &err)) {
    GTA67_LOG_WARN("loadTexture '%s' failed: %s", name.c_str(), err.c_str());
    setLastError(kErrResource + 1, "loadTexture failed: " + name + " (" + err + ")");
    return nullptr;
  }
  auto r = std::make_shared<Resource>();
  r->type = ResType::Texture;
  r->name = name;
  r->id = util::KeyGen::getKey(name.c_str());
  r->image = std::move(img);
  std::lock_guard<std::mutex> lock(mutex_);
  cache_[name] = r;
  return r;
}

std::shared_ptr<const Resource> ResourceManager::loadMesh(const std::string& name) {
  if (auto c = cached(name, ResType::Mesh)) return c;
  std::vector<std::uint8_t> raw;
  std::string err;
  MeshData m;
  if (!readAll(name, raw) || !decodeG67M(raw, m, &err)) {
    GTA67_LOG_WARN("loadMesh '%s' failed: %s", name.c_str(), err.c_str());
    setLastError(kErrResource + 2, "loadMesh failed: " + name + " (" + err + ")");
    return nullptr;
  }
  auto r = std::make_shared<Resource>();
  r->type = ResType::Mesh;
  r->name = name;
  r->id = util::KeyGen::getKey(name.c_str());
  r->mesh = std::move(m);
  std::lock_guard<std::mutex> lock(mutex_);
  cache_[name] = r;
  return r;
}

std::shared_ptr<const Resource> ResourceManager::loadAudio(const std::string& name) {
  if (auto c = cached(name, ResType::Audio)) return c;
  std::vector<std::uint8_t> raw;
  std::string err;
  PcmAudio a;
  if (!readAll(name, raw) || !decodeWAV(raw, a, &err)) {
    GTA67_LOG_WARN("loadAudio '%s' failed: %s", name.c_str(), err.c_str());
    setLastError(kErrResource + 3, "loadAudio failed: " + name + " (" + err + ")");
    return nullptr;
  }
  auto r = std::make_shared<Resource>();
  r->type = ResType::Audio;
  r->name = name;
  r->id = util::KeyGen::getKey(name.c_str());
  r->audio = std::move(a);
  std::lock_guard<std::mutex> lock(mutex_);
  cache_[name] = r;
  return r;
}

std::shared_ptr<const Resource> ResourceManager::loadBytes(const std::string& name) {
  if (auto c = cached(name, ResType::Bytes)) return c;
  std::vector<std::uint8_t> raw;
  if (!readAll(name, raw)) {
    setLastError(kErrResource + 4, "loadBytes failed: " + name);
    return nullptr;
  }
  auto r = std::make_shared<Resource>();
  r->type = ResType::Bytes;
  r->name = name;
  r->id = util::KeyGen::getKey(name.c_str());
  r->bytes = std::move(raw);
  std::lock_guard<std::mutex> lock(mutex_);
  cache_[name] = r;
  return r;
}

void ResourceManager::unload(const std::string& name) {
  std::lock_guard<std::mutex> lock(mutex_);
  cache_.erase(name);
}

void ResourceManager::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  cache_.clear();
}

std::size_t ResourceManager::cachedCount() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return cache_.size();
}

std::size_t ResourceManager::cachedBytes() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::size_t n = 0;
  for (const auto& kv : cache_) n += kv.second->byteSize();
  return n;
}

}  // namespace res
}  // namespace gta67
