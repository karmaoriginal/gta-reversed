#include "gta67/platform/host/host_fs.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace gta67 {
namespace platform {
namespace {

std::vector<std::uint8_t> readAll(const std::string& path, bool& ok) {
  std::ifstream f(path, std::ios::binary);
  if (!f) {
    ok = false;
    return {};
  }
  f.seekg(0, std::ios::end);
  const auto n = f.tellg();
  f.seekg(0, std::ios::beg);
  std::vector<std::uint8_t> buf(n > 0 ? static_cast<size_t>(n) : 0);
  if (!buf.empty()) f.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
  ok = static_cast<bool>(f);
  return buf;
}

class MemStream : public hal::IStream {
 public:
  MemStream(std::vector<std::uint8_t> data, bool writable) : buf_(std::move(data)), writable_(writable) {}
  std::size_t read(void* dst, std::size_t n) override {
    const std::size_t avail = buf_.size() > pos_ ? buf_.size() - pos_ : 0;
    const std::size_t k = n < avail ? n : avail;
    if (k) std::memcpy(dst, buf_.data() + pos_, k);
    pos_ += k;
    return k;
  }
  std::size_t write(const void* src, std::size_t n) override {
    if (!writable_) return 0;
    if (pos_ + n > buf_.size()) buf_.resize(pos_ + n);
    std::memcpy(buf_.data() + pos_, src, n);
    pos_ += n;
    return n;
  }
  std::size_t size() override { return buf_.size(); }
  bool seek(std::size_t p) override {
    if (p > buf_.size()) return false;
    pos_ = p;
    return true;
  }
  std::size_t tell() override { return pos_; }

 protected:
  std::vector<std::uint8_t> buf_;
  std::size_t pos_ = 0;
  bool writable_ = false;
};

class UserFileStream : public MemStream {
 public:
  UserFileStream(std::string path, std::vector<std::uint8_t> data)
      : MemStream(std::move(data), true), path_(std::move(path)) {}
  ~UserFileStream() override {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path_).parent_path(), ec);
    std::ofstream f(path_, std::ios::binary | std::ios::trunc);
    if (f && !buf_.empty())
      f.write(reinterpret_cast<const char*>(buf_.data()), static_cast<std::streamsize>(buf_.size()));
  }

 private:
  std::string path_;
};

}  // namespace

HostFileSystem::HostFileSystem(std::string assetRoot, std::string userRoot)
    : asset_root_(std::move(assetRoot)), user_root_(std::move(userRoot)) {}

std::unique_ptr<hal::IStream> HostFileSystem::openAsset(std::string_view path) {
  bool ok = false;
  auto data = readAll(asset_root_ + "/" + std::string(path), ok);
  if (!ok) return nullptr;
  return std::make_unique<MemStream>(std::move(data), false);
}

std::unique_ptr<hal::IStream> HostFileSystem::openUserFile(std::string_view name, bool write) {
  const std::string full = user_root_ + "/" + std::string(name);
  bool ok = false;
  auto data = readAll(full, ok);
  if (!write) {
    if (!ok) return nullptr;
    return std::make_unique<MemStream>(std::move(data), false);
  }
  if (!ok) data.clear();
  return std::make_unique<UserFileStream>(full, std::move(data));
}

}  // namespace platform
}  // namespace gta67
