#pragma once

// Log de plataforma host: vuelca a stderr.

#include <cstdio>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class StderrLog : public hal::IPlatformLog {
 public:
  void write(int level, std::string_view msg) override {
    std::fprintf(stderr, "[plat:%d] %.*s\n", level, static_cast<int>(msg.size()), msg.data());
  }
};

}  // namespace platform
}  // namespace gta67
