#pragma once

// Reloj host monotónico (steady_clock).

#include <chrono>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class HostClock : public hal::IClock {
 public:
  std::uint64_t nowNanos() override {
    return static_cast<std::uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
  }
};

}  // namespace platform
}  // namespace gta67
