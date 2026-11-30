#pragma once

#ifndef __ANDROID__
#error "android_clock.h solo compila en Android (NDK)"
#endif

#include <time.h>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class AndroidClock : public hal::IClock {
 public:
  std::uint64_t nowNanos() override {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ull +
           static_cast<std::uint64_t>(ts.tv_nsec);
  }
};

}  // namespace platform
}  // namespace gta67
