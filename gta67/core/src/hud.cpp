#include "gta67/ui/hud.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "gta67/ui/font.h"

namespace gta67 {
namespace ui {

Hud::Hud(std::uint32_t canvasW, std::uint32_t canvasH)
    : w_(canvasW ? canvasW : 1), h_(canvasH ? canvasH : 1), canvas_(w_ * h_ * 4, 0) {}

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
  char buf[64];
  std::snprintf(buf, sizeof(buf), "$%d", money);
  text(8, 8, buf, 0x33FF33FFu, 2);
  if (wanted > 0) {
    std::snprintf(buf, sizeof(buf), "WANTED %d", wanted);
    const int tw = 8 * (kGlyphW + 1) * 2;
    text(static_cast<int>(w_) - tw - 8, 8, buf, 0xFF3333FFu, 2);
  }
  // Barra de vida (fondo + relleno) abajo-izquierda.
  const int bw = 120, bh = 10, bx = 8, by = static_cast<int>(h_) - 22;
  rect(bx - 1, by - 1, bw + 2, bh + 2, 0x000000AAu);
  rect(bx, by, bw, bh, 0x330000FFu);
  rect(bx, by, static_cast<int>(bw * health_), bh, 0xFF3333FFu);
}

void Hud::drawObjective(const std::string& text) {
  if (text.empty()) return;
  this->text(8, 30, text, 0xFFFFFFFFu, 2);
}

void Hud::drawSpeed(float kmh) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%3.0f KM/H", kmh < 0 ? 0 : kmh);
  const int tw = 8 * (kGlyphW + 1) * 2;
  text(static_cast<int>(w_) - tw - 8, static_cast<int>(h_) - 26, buf, 0xFFFFFFFFu, 2);
}

void Hud::drawMinimap(int cx, int cy, int r, float playerHeading,
                      const std::vector<MapDot>& dots) {
  circle(cx, cy, r, 0x000000AAu, true);
  circle(cx, cy, r, 0xFFFFFFFFu, false);
  const float range = 120.0f;
  const float ch = std::cos(-playerHeading), sh = std::sin(-playerHeading);
  for (const auto& d : dots) {
    const float rx = (d.dx * ch - d.dz * sh) / range;
    const float ry = (d.dx * sh + d.dz * ch) / range;
    if (rx * rx + ry * ry > 1.0f) continue;
    circle(cx + static_cast<int>(rx * r), cy + static_cast<int>(ry * r), 2, d.color, true);
  }
  // Flecha del jugador (triángulo simple).
  pixel(cx, cy - 4, 0xFFFFFFFFu);
  pixel(cx - 2, cy + 2, 0xFFFFFFFFu);
  pixel(cx, cy + 1, 0xFFFFFFFFu);
  pixel(cx + 2, cy + 2, 0xFFFFFFFFu);
}

void Hud::drawTouchControls() {
  // Stick izquierdo + botones derechos (guías semitransparentes).
  const int sy = static_cast<int>(h_) - 70;
  circle(60, sy, 34, 0xFFFFFF44u, false);
  circle(60, sy, 12, 0xFFFFFF44u, true);
  circle(static_cast<int>(w_) - 60, sy, 22, 0xFFFFFF44u, false);
  circle(static_cast<int>(w_) - 120, sy - 30, 16, 0xFFFFFF44u, false);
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
