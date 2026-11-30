#pragma once

#ifndef __ANDROID__
#error "android_log.h solo compila en Android (NDK)"
#endif

#include <android/log.h>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

// IPlatformLog -> logcat (tag gta67).
class AndroidLog : public hal::IPlatformLog {
 public:
  void write(int level, std::string_view msg) override {
    android_LogPriority prio = ANDROID_LOG_INFO;
    switch (level) {
      case 0: prio = ANDROID_LOG_VERBOSE; break;
      case 1: prio = ANDROID_LOG_DEBUG; break;
      case 2: prio = ANDROID_LOG_INFO; break;
      case 3: prio = ANDROID_LOG_WARN; break;
      case 4: prio = ANDROID_LOG_ERROR; break;
      default: prio = ANDROID_LOG_FATAL; break;
    }
    __android_log_write(prio, "gta67", std::string(msg).c_str());
  }
};

}  // namespace platform
}  // namespace gta67
