#pragma once

#ifndef __ANDROID__
#error "android_fs.h solo compila en Android (NDK)"
#endif

#include <string>

#include "gta67/hal/hal.h"

struct AAssetManager;

namespace gta67 {
namespace platform {

// FS Android: assets via AAssetManager (RO) + internalDataPath (user RW).
class AndroidFileSystem : public hal::IFileSystem {
 public:
  AndroidFileSystem(AAssetManager* assets, std::string userDir);
  std::unique_ptr<hal::IStream> openAsset(std::string_view path) override;
  std::unique_ptr<hal::IStream> openUserFile(std::string_view name, bool write) override;

 private:
  AAssetManager* assets_ = nullptr;
  std::string user_dir_;
};

}  // namespace platform
}  // namespace gta67
