#pragma once

// FS host: assets = carpeta de solo lectura; user = carpeta lectura/escritura.

#include <string>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class HostFileSystem : public hal::IFileSystem {
 public:
  HostFileSystem(std::string assetRoot, std::string userRoot);
  std::unique_ptr<hal::IStream> openAsset(std::string_view path) override;
  std::unique_ptr<hal::IStream> openUserFile(std::string_view name, bool write) override;

 private:
  std::string asset_root_, user_root_;
};

}  // namespace platform
}  // namespace gta67
