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
    if (action != Down) return;  // Move huérfano (p.ej. tras resume): ignorar
    const ui::TouchLayout l(width_, height_);
    const ui::TouchZone z = ui::classifyTouch(l, x, y, inVehicle_);
    if (z == ui::TouchZone::Minimap) return;  // visual: no roba toques
    // Un solo stick y una sola cámara: el primer dedo manda.
    for (const auto& kv : pointers_) {
      if (kv.second.zone == z && (z == ui::TouchZone::Stick || z == ui::TouchZone::Camera))
        return;
    }
    Pointer p;
    p.startX = p.x = x;
    p.startY = p.y = y;
    p.zone = z;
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
  const ui::TouchLayout l(width_, height_);
  const ui::TouchCircle st = l.stick();
  for (const auto& kv : pointers_) {
    const Pointer& p = kv.second;
    switch (p.zone) {
      case ui::TouchZone::Stick:
        // Centro fijo (el dibujado): Y de pantalla crece abajo; el juego usa
        // -Y = adelante, así que el signo sale solo (arriba => negativo).
        pad1.leftX = math::clampf((p.x - st.cx) / st.r, -1.0f, 1.0f);
        pad1.leftY = math::clampf((p.y - st.cy) / st.r, -1.0f, 1.0f);
        break;
      case ui::TouchZone::Jump:
        if (ui::inCircle(p.x, p.y, l.btnJump(), 1.5f)) pad1.jump = true;
        break;
      case ui::TouchZone::Enter:
        if (ui::inCircle(p.x, p.y, l.btnEnter(), 1.5f)) pad1.enterExit = true;
        break;
      case ui::TouchZone::Sprint:
        if (ui::inCircle(p.x, p.y, l.btnSprint(), 1.5f)) pad1.sprint = true;
        break;
      case ui::TouchZone::Brake:
        if (inVehicle_ && ui::inCircle(p.x, p.y, l.btnBrake(), 1.5f))
          pad1.handbrake = true;
        break;
      case ui::TouchZone::Camera:
        pad1.rightX = math::clampf((p.x - p.startX) / (width_ * 0.25f), -1.0f, 1.0f);
        pad1.rightY = math::clampf((p.y - p.startY) / (height_ * 0.25f), -1.0f, 1.0f);
        break;
      case ui::TouchZone::Minimap:
        break;
    }
  }
}

}  // namespace platform
}  // namespace gta67
