#pragma once

// Gestor de recursos: carga vía IFileSystem (+paquete opcional), decodifica
// (TGA/WAV/G67M), cachea por hash de nombre con shared_ptr. Thread-safe.

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "gta67/hal/hal.h"
#include "gta67/res/formats.h"

namespace gta67 {
namespace res {

enum class ResType : std::uint8_t { Bytes, Texture, Mesh, Audio };

struct Resource {
  ResType type = ResType::Bytes;
  std::uint32_t id = 0;  // KeyGen::getKey(nombre)
  std::string name;
  ImageRGBA image;
  MeshData mesh;
  PcmAudio audio;
  std::vector<std::uint8_t> bytes;  // Bytes crudos (o copia de respaldo)
  std::size_t byteSize() const;
};

class ResourceManager {
 public:
  explicit ResourceManager(hal::IFileSystem* fs);
  ResourceManager(const ResourceManager&) = delete;
  ResourceManager& operator=(const ResourceManager&) = delete;

  void setPackage(PakReader* pak);  // opcional; nullptr = solo FS

  std::shared_ptr<const Resource> loadTexture(const std::string& name);
  std::shared_ptr<const Resource> loadMesh(const std::string& name);
  std::shared_ptr<const Resource> loadAudio(const std::string& name);
  std::shared_ptr<const Resource> loadBytes(const std::string& name);

  void unload(const std::string& name);
  void clear();
  std::size_t cachedCount() const;
  std::size_t cachedBytes() const;

 private:
  bool readAll(const std::string& name, std::vector<std::uint8_t>& out);
  std::shared_ptr<const Resource> cached(const std::string& name, ResType want);

  hal::IFileSystem* fs_ = nullptr;
  PakReader* pak_ = nullptr;
  mutable std::mutex mutex_;
  std::unordered_map<std::string, std::shared_ptr<const Resource>> cache_;
};

}  // namespace res
}  // namespace gta67
