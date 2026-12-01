#pragma once

#include <cstdint>

// Layout táctil COMPARTIDO entre el HUD (dibuja) y el input (mapea).
// Una sola fuente de verdad: si un botón se dibuja aquí, el toque cae aquí.
//
// Unidad base u = altura / 270 (el lienzo HUD histórico es 480x270).
// Todo anclado a bordes, válido en cualquier aspecto/orientación.
// Coordenadas en píxeles del lienzo (HUD) o de pantalla (input): ambas usan el
// mismo aspecto, así que las fracciones coinciden.

namespace gta67 {
namespace ui {

struct TouchCircle {
  float cx = 0, cy = 0, r = 1;
};

class TouchLayout {
 public:
  TouchLayout(float w, float h) : w_(w > 0 ? w : 1), h_(h > 0 ? h : 1) {}

  float w() const { return w_; }
  float h() const { return h_; }
  float u() const { return h_ / 270.0f; }  // unidad base

  // Stick izquierdo: centro FIJO abajo-izquierda (el mapeo es relativo a él).
  TouchCircle stick() const { return {60.0f * u(), h_ - 70.0f * u(), 34.0f * u()}; }
  float stickKnobR() const { return 12.0f * u(); }
  // Minimapa: solo visual; los toques que empiezan aquí se ignoran.
  TouchCircle minimap() const { return {60.0f * u(), 100.0f * u(), 44.0f * u()}; }
  // Botones derechos (letras J/E/S/B en el HUD).
  TouchCircle btnJump() const { return {w_ - 60.0f * u(), h_ - 70.0f * u(), 28.0f * u()}; }
  TouchCircle btnEnter() const { return {w_ - 130.0f * u(), h_ - 60.0f * u(), 20.0f * u()}; }
  TouchCircle btnSprint() const { return {w_ - 125.0f * u(), h_ - 125.0f * u(), 18.0f * u()}; }
  TouchCircle btnBrake() const { return {w_ - 60.0f * u(), h_ - 160.0f * u(), 18.0f * u()}; }

 private:
  float w_ = 1, h_ = 1;
};

enum class TouchZone : std::uint8_t {
  Minimap,  // ignorar (visual)
  Stick,
  Jump,
  Enter,
  Sprint,
  Brake,
  Camera,  // arrastre libre en mitad derecha
};

inline bool inCircle(float x, float y, TouchCircle c, float slack = 1.0f) {
  const float dx = x - c.cx, dy = y - c.cy;
  const float rr = c.r * slack;
  return dx * dx + dy * dy <= rr * rr;
}

// Clasifica el punto inicial de un toque. brakeOn=false (a pie) => la zona de
// freno se trata como cámara (el botón no se dibuja).
inline TouchZone classifyTouch(const TouchLayout& l, float x, float y, bool brakeOn) {
  if (inCircle(x, y, l.minimap())) return TouchZone::Minimap;
  if (inCircle(x, y, l.btnJump())) return TouchZone::Jump;
  if (inCircle(x, y, l.btnEnter())) return TouchZone::Enter;
  if (inCircle(x, y, l.btnSprint())) return TouchZone::Sprint;
  if (brakeOn && inCircle(x, y, l.btnBrake())) return TouchZone::Brake;
  return x < l.w() * 0.5f ? TouchZone::Stick : TouchZone::Camera;
}

}  // namespace ui
}  // namespace gta67
