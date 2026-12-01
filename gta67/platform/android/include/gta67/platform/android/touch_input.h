#pragma once

#ifndef __ANDROID__
#error "touch_input.h solo compila en Android (NDK)"
#endif

#include <cstdint>
#include <unordered_map>

#include "gta67/hal/hal.h"
#include "gta67/ui/touch_layout.h"

namespace gta67 {
namespace platform {

// Entrada táctil (F9):
// - mitad izquierda: stick analógico de centro FIJO (el dibujado por el HUD).
// - mitad derecha: botones J/E/S/(B en vehículo) o arrastre de cámara.
// - toques sobre el minimapa se ignoran (es solo visual).
// Convención del juego: stick arriba = -Y (avanzar), derecha = +X.
class TouchInput : public hal::IInput {
 public:
  enum Action : std::uint8_t { Down = 0, Move = 1, Up = 2 };

  void setScreenSize(float w, float h);
  void setInVehicle(bool v) { inVehicle_ = v; }  // muestra/mapea el botón B
  void feedTouch(Action action, std::int32_t pointerId, float x, float y);
  void reset();
  void poll(hal::PadState& pad1, hal::PadState& pad2, hal::SystemKeys& sys) override;

 private:
  struct Pointer {
    float startX = 0, startY = 0, x = 0, y = 0;
    ui::TouchZone zone = ui::TouchZone::Camera;
  };
  std::unordered_map<std::int32_t, Pointer> pointers_;
  float width_ = 1.0f, height_ = 1.0f;
  bool inVehicle_ = false;
};

}  // namespace platform
}  // namespace gta67
