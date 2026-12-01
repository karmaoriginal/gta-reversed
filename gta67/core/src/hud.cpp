#include "gta67/ui/hud.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "gta67/ui/font.h"
#include "gta67/ui/touch_layout.h"

namespace gta67 {
namespace ui {
namespace {

int iround(float v) { return static_cast<int>(v + 0.5f); }

}  // namespace

Hud::Hud(std::uint32_t canvasW, std::uint32_t canvasH)
    : w_(canvasW ? canvasW : 1), h_(canvasH ? canvasH : 1), canvas_(w_ * h_ * 4, 0) {}

void Hud::resize(std::uint32_t canvasW, std::uint32_t canvasH) {
  if (canvasW == 0) canvasW = 1;
  if (canvasH == 0) canvasH = 1;
  if (canvasW == w_ && canvasH == h_) return;
  w_ = canvasW;
  h_ = canvasH;
  canvas_.assign(static_cast<std::size_t>(w_) * h_ * 4, 0);
  dirty_ = true;
}

int Hud::textScale() const {
  const int t = iround(static_cast<float>(h_) / 180.0f);
  return t < 2 ? 2 : t;  // 270p => 2 (idéntico a antes), 540p => 3
}

void Hud::clear() {
  std::fill(canvas_.begin(), canvas_.end(), 0);
  dirty_ = true;
}

void Hud::pixel(int x, int y, std::uint32_t rgba) {
  if (x < 0 || y < 0 || x >= static_cast<int>(w_) || y >= static_cast<int>(h_)) return;
  std::uint8_t* d = canvas_.data() + (static_cast<std::size_t>(y) * w_ + x) * 4;
  const std::uint8_t sa = static_cast<std::uint8_t>(rgba & 0xFF);
  if (sa == 255) {
    d[0] = static_cast<std::uint8_t>((rgba >> 24) & 0xFF);
    d[1] = static_cast<std::uint8_t>((rgba >> 16) & 0xFF);
    d[2] = static_cast<std::uint8_t>((rgba >> 8) & 0xFF);
    d[3] = 255;
  } else if (sa != 0) {
    // "over" simplificado sobre fondo (el lienzo arranca transparente).
    d[0] = static_cast<std::uint8_t>((rgba >> 24) & 0xFF);
    d[1] = static_cast<std::uint8_t>((rgba >> 16) & 0xFF);
    d[2] = static_cast<std::uint8_t>((rgba >> 8) & 0xFF);
    if (sa > d[3]) d[3] = sa;
  }
  dirty_ = true;
}

void Hud::rect(int x, int y, int w, int h, std::uint32_t rgba) {
  for (int j = 0; j < h; ++j)
    for (int i = 0; i < w; ++i) pixel(x + i, y + j, rgba);
}

void Hud::circle(int cx, int cy, int r, std::uint32_t rgba, bool fill) {
  if (r <= 0) return;
  for (int y = -r; y <= r; ++y) {
    for (int x = -r; x <= r; ++x) {
      const int d2 = x * x + y * y;
      if (fill ? (d2 <= r * r) : (d2 <= r * r && d2 >= (r - 1) * (r - 1))) pixel(cx + x, cy + y, rgba);
    }
  }
}

void Hud::text(int x, int y, const std::string& s, std::uint32_t rgba, int scale) {
  if (scale < 1) scale = 1;
  if (scale > 8) scale = 8;
  int cx = x;
  for (char c : s) {
    if (c == '\n') {
      cx = x;
      y += (kGlyphH + 1) * scale;
      continue;
    }
    for (int gy = 0; gy < kGlyphH; ++gy)
      for (int gx = 0; gx < kGlyphW; ++gx)
        if (glyphPixel(c, gx, gy)) rect(cx + gx * scale, y + gy * scale, scale, scale, rgba);
    cx += (kGlyphW + 1) * scale;
  }
}

void Hud::drawStatus(int money, int wanted, float health01) {
  health_ = health01 < 0 ? 0 : (health01 > 1 ? 1 : health01);
  const float s = uiScale();
  const int t = textScale();
  char buf[64];
  std::snprintf(buf, sizeof(buf), "$%d", money);
  text(iround(8 * s), iround(8 * s), buf, 0x33FF33FFu, t);
  if (wanted > 0) {
    std::snprintf(buf, sizeof(buf), "WANTED %d", wanted);
    const int tw = 8 * (kGlyphW + 1) * t;
    text(static_cast<int>(w_) - tw - iround(8 * s), iround(8 * s), buf, 0xFF3333FFu, t);
  }
  // Barra de vida (fondo + relleno) abajo-izquierda.
  const int bw = iround(120 * s), bh = iround(10 * s) < 6 ? 6 : iround(10 * s);
  const int bx = iround(8 * s), by = static_cast<int>(h_) - iround(22 * s);
  rect(bx - 1, by - 1, bw + 2, bh + 2, 0x000000AAu);
  rect(bx, by, bw, bh, 0x330000FFu);
  rect(bx, by, static_cast<int>(bw * health_), bh, 0xFF3333FFu);
}

void Hud::drawObjective(const std::string& text) {
  if (text.empty()) return;
  const float s = uiScale();
  const int t = textScale();
  // Debajo del dinero, con aire (en 270p: y=30, idéntico a antes).
  const int y = iround(8 * s) + (kGlyphH + 1) * t + iround(6 * s);
  this->text(iround(8 * s), y, text, 0xFFFFFFFFu, t);
}

void Hud::drawSpeed(float kmh) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%3.0f KM/H", kmh < 0 ? 0 : kmh);
  const float s = uiScale();
  const int t = textScale();
  const int tw = 8 * (kGlyphW + 1) * t;
  text(static_cast<int>(w_) - tw - iround(8 * s), static_cast<int>(h_) - iround(26 * s), buf,
       0xFFFFFFFFu, t);
}

void Hud::drawMinimap(int cx, int cy, int r, float playerHeading,
                      const std::vector<MapDot>& dots) {
  circle(cx, cy, r, 0x000000AAu, true);
  circle(cx, cy, r, 0xFFFFFFFFu, false);
  const int k = iround(uiScale()) < 1 ? 1 : iround(uiScale());
  const float range = 120.0f;
  const float ch = std::cos(-playerHeading), sh = std::sin(-playerHeading);
  for (const auto& d : dots) {
    const float rx = (d.dx * ch - d.dz * sh) / range;
    const float ry = (d.dx * sh + d.dz * ch) / range;
    if (rx * rx + ry * ry > 1.0f) continue;
    circle(cx + static_cast<int>(rx * r), cy + static_cast<int>(ry * r), 2 * k, d.color, true);
  }
  // Flecha del jugador (triángulo simple).
  pixel(cx, cy - 4 * k, 0xFFFFFFFFu);
  pixel(cx - 2 * k, cy + 2 * k, 0xFFFFFFFFu);
  pixel(cx, cy + 1 * k, 0xFFFFFFFFu);
  pixel(cx + 2 * k, cy + 2 * k, 0xFFFFFFFFu);
}

void Hud::drawTouchControls(const hal::PadState& pad, bool inVehicle) {
  // Mismas zonas que TouchInput (touch_layout.h): el knob sigue al stick y los
  // botones se encienden al pulsarse. Letras: J saltar, E entrar/salir,
  // S correr, B freno de mano (solo en vehículo).
  const TouchLayout l(static_cast<float>(w_), static_cast<float>(h_));
  const TouchCircle st = l.stick();
  const int sx = iround(st.cx), sy = iround(st.cy);
  circle(sx, sy, iround(st.r), 0xFFFFFF66u, false);
  const float knobTravel = (st.r - l.stickKnobR()) * 0.9f;
  const int kx = sx + iround(pad.leftX * knobTravel);
  const int ky = sy + iround(pad.leftY * knobTravel);
  circle(kx, ky, iround(l.stickKnobR()), 0xFFFFFF99u, true);
  auto button = [&](TouchCircle b, char label, bool pressed) {
    const int bx = iround(b.cx), by = iround(b.cy), br = iround(b.r);
    if (pressed) circle(bx, by, br, 0x66FF66AAu, true);
    circle(bx, by, br, 0xFFFFFFFFu, false);
    const int ts = iround(b.r / 9.0f) < 1 ? 1 : iround(b.r / 9.0f);
    const char s[2] = {label, '\0'};
    text(bx - (kGlyphW * ts) / 2, by - (kGlyphH * ts) / 2, s,
         pressed ? 0x002200FFu : 0xFFFFFFFFu, ts);
  };
  button(l.btnJump(), 'J', pad.jump);
  button(l.btnEnter(), 'E', pad.enterExit);
  button(l.btnSprint(), 'S', pad.sprint);
  if (inVehicle) button(l.btnBrake(), 'B', pad.handbrake);
}

void Hud::render(gfx::Renderer& renderer, std::uint32_t screenW, std::uint32_t screenH) {
  if (dirty_) {
    if (tex_ != hal::kInvalidTexture) renderer.destroyTexture(tex_);
    tex_ = renderer.createTexture(w_, h_, canvas_);
    dirty_ = false;
    ++uploads_;
  }
  if (tex_ != hal::kInvalidTexture)
    renderer.drawTexturedQuad2D(tex_, 0, 0, static_cast<float>(screenW),
                                static_cast<float>(screenH));
}

void Hud::release(gfx::Renderer& renderer) {
  if (tex_ != hal::kInvalidTexture) {
    renderer.destroyTexture(tex_);
    tex_ = hal::kInvalidTexture;
  }
}

std::size_t Hud::pixelCount() const {
  std::size_t n = 0;
  for (std::size_t i = 3; i < canvas_.size(); i += 4)
    if (canvas_[i] != 0) ++n;
  return n;
}

}  // namespace ui
}  // namespace gta67
