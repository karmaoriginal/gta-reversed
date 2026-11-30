#include "gta67/platform/android/touch_input.h"

#ifndef __ANDROID__
#error "touch_input.cpp solo compila en Android (NDK)"
#endif

#include "gta67/math/vec.h"

namespace gta67 {
namespace platform {

void TouchInput::setScreenSize(float w, float h) {
  if (w > 0) width_ = w;
  if (h > 0) height_ = h;
}

void TouchInput::feedTouch(Action action, std::int32_t pointerId, float x, float y) {
  if (action == Up) {
    pointers_.erase(pointerId);
    return;
  }
  auto it = pointers_.find(pointerId);
  if (it == pointers_.end()) {
    Pointer p;
    p.startX = p.x = x;
    p.startY = p.y = y;
    p.leftSide = x < width_ * 0.5f;
    pointers_.emplace(pointerId, p);
  } else {
    it->second.x = x;
    it->second.y = y;
  }
}

void TouchInput::reset() { pointers_.clear(); }

void TouchInput::poll(hal::PadState& pad1, hal::PadState& pad2, hal::SystemKeys& sys) {
  pad1 = hal::PadState{};
  pad2 = hal::PadState{};
  sys = hal::SystemKeys{};
  const float radius = height_ * 0.12f;  // radio del stick virtual
  for (const auto& [id, p] : pointers_) {
    (void)id;
    if (p.leftSide) {
      pad1.leftX = math::clampf((p.x - p.startX) / radius, -1.0f, 1.0f);
      pad1.leftY = math::clampf((p.y - p.startY) / radius, -1.0f, 1.0f);
    } else {
      pad1.rightX = math::clampf((p.x - p.startX) / (width_ * 0.25f), -1.0f, 1.0f);
      pad1.rightY = math::clampf((p.y - p.startY) / (height_ * 0.25f), -1.0f, 1.0f);
    }
  }
}

}  // namespace platform
}  // namespace gta67
