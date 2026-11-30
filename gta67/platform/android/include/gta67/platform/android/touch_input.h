#pragma once

#ifndef __ANDROID__
#error "touch_input.h solo compila en Android (NDK)"
#endif

#include <cstdint>
#include <unordered_map>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

// Entrada táctil básica (mapeo completo en F9):
// - toque en mitad izquierda: stick analógico virtual (origen = punto inicial).
// - arrastre en mitad derecha: cámara (rightX/rightY).
class TouchInput : public hal::IInput {
 public:
  enum Action : std::uint8_t { Down = 0, Move = 1, Up = 2 };

  void setScreenSize(float w, float h);
  void feedTouch(Action action, std::int32_t pointerId, float x, float y);
  void reset();
  void poll(hal::PadState& pad1, hal::PadState& pad2, hal::SystemKeys& sys) override;

 private:
  struct Pointer {
    float startX = 0, startY = 0, x = 0, y = 0;
    bool leftSide = true;
  };
  std::unordered_map<std::int32_t, Pointer> pointers_;
  float width_ = 1.0f, height_ = 1.0f;
};

}  // namespace platform
}  // namespace gta67
