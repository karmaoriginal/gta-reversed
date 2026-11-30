#include "gta67/platform/android/android_fs.h"

#ifndef __ANDROID__
#error "android_fs.cpp solo compila en Android (NDK)"
#endif

#include <android/asset_manager.h>

#include <cstdio>
#include <cstring>
#include <vector>

namespace gta67 {
namespace platform {
namespace {

class AssetStream : public hal::IStream {
 public:
  explicit AssetStream(AAsset* a) : asset_(a) {}
  ~AssetStream() override {
    if (asset_) AAsset_close(asset_);
  }
  std::size_t read(void* dst, std::size_t n) override {
    if (!asset_) return 0;
    return static_cast<std::size_t>(AAsset_read(asset_, dst, n));
  }
  std::size_t write(const void*, std::size_t) override { return 0; }
  std::size_t size() override {
    return asset_ ? static_cast<std::size_t>(AAsset_getLength64(asset_)) : 0;
  }
  bool seek(std::size_t pos) override {
    if (!asset_) return false;
    return AAsset_seek64(asset_, static_cast<off64_t>(pos), SEEK_SET) >= 0;
  }
  std::size_t tell() override {
    if (!asset_) return 0;
    return static_cast<std::size_t>(AAsset_seek64(asset_, 0, SEEK_CUR));
  }

 private:
  AAsset* asset_ = nullptr;
};

class UserStream : public hal::IStream {
 public:
  UserStream(std::string path, bool write) {
    file_ = std::fopen(path.c_str(), write ? "w+b" : "rb");
    if (!file_ && write) file_ = std::fopen(path.c_str(), "w+b");
    if (!file_ && !write) file_ = std::fopen(path.c_str(), "rb");
    writable_ = write;
  }
  ~UserStream() override {
    if (file_) std::fclose(file_);
  }
  bool ok() const { return file_ != nullptr; }
  std::size_t read(void* dst, std::size_t n) override {
    return file_ ? std::fread(dst, 1, n, file_) : 0;
  }
  std::size_t write(const void* src, std::size_t n) override {
    if (!file_ || !writable_) return 0;
    return std::fwrite(src, 1, n, file_);
  }
  std::size_t size() override {
    if (!file_) return 0;
    const long cur = std::ftell(file_);
    std::fseek(file_, 0, SEEK_END);
    const long end = std::ftell(file_);
    std::fseek(file_, cur, SEEK_SET);
    return end > 0 ? static_cast<std::size_t>(end) : 0;
  }
  bool seek(std::size_t pos) override {
    return file_ && std::fseek(file_, static_cast<long>(pos), SEEK_SET) == 0;
  }
  std::size_t tell() override {
    if (!file_) return 0;
    const long p = std::ftell(file_);
    return p > 0 ? static_cast<std::size_t>(p) : 0;
  }

 private:
  std::FILE* file_ = nullptr;
  bool writable_ = false;
};

}  // namespace

AndroidFileSystem::AndroidFileSystem(AAssetManager* assets, std::string userDir)
    : assets_(assets), user_dir_(std::move(userDir)) {}

std::unique_ptr<hal::IStream> AndroidFileSystem::openAsset(std::string_view path) {
  if (!assets_) return nullptr;
  AAsset* a = AAssetManager_open(assets_, std::string(path).c_str(), AASSET_MODE_RANDOM);
  if (!a) return nullptr;
  return std::make_unique<AssetStream>(a);
}

std::unique_ptr<hal::IStream> AndroidFileSystem::openUserFile(std::string_view name, bool write) {
  const std::string full = user_dir_ + "/" + std::string(name);
  auto s = std::make_unique<UserStream>(full, write);
  if (!s->ok()) return nullptr;
  return s;
}

}  // namespace platform
}  // namespace gta67
