#pragma once

// HUD: lienzo CPU (texto 5x7 + primitivas) que se sube como UNA textura y se
// dibuja en un solo quad a pantalla completa. Barras/botones van como quads.
// Pensado para móvil: pocos draws, re-subida solo si cambia (dirty).

#include <cstdint>
#include <string>
#include <vector>

#include "gta67/gfx/renderer.h"
#include "gta67/hal/hal.h"

namespace gta67 {
namespace ui {

struct MapDot {
  float dx = 0.0f, dz = 0.0f;  // relativo al jugador (m)
  std::uint32_t color = 0xFFFFFFFFu;
};

class Hud {
 public:
  Hud(std::uint32_t canvasW = 480, std::uint32_t canvasH = 270);
  Hud(const Hud&) = delete;
  Hud& operator=(const Hud&) = delete;

  void clear();
  // Re-dimensiona el lienzo (el llamante debe liberar la textura primero con
  // release(): la textura vieja tiene otro tamaño). Mantiene el aspecto de
  // pantalla para no estirar: el llamante pasa w/h con el mismo aspecto.
  void resize(std::uint32_t canvasW, std::uint32_t canvasH);
  float uiScale() const { return static_cast<float>(h_) / 270.0f; }
  void text(int x, int y, const std::string& s, std::uint32_t rgba, int scale = 2);
  void rect(int x, int y, int w, int h, std::uint32_t rgba);
  void circle(int cx, int cy, int r, std::uint32_t rgba, bool fill = true);
  void pixel(int x, int y, std::uint32_t rgba);

  // Widgets de juego (coordenadas del lienzo).
  void drawStatus(int money, int wanted, float health01);
  void drawObjective(const std::string& text);
  void drawSpeed(float kmh);
  void drawMinimap(int cx, int cy, int r, float playerHeading,
                   const std::vector<MapDot>& dots);
  // Stick + botones según touch_layout.h (mismas zonas que el input real):
  // el knob sigue al stick y los botones se encienden al pulsarse.
  // inVehicle muestra el freno de mano (B). Sin args = guías neutras.
  void drawTouchControls(const hal::PadState& pad = hal::PadState(),
                         bool inVehicle = false);

  // Sube la textura si cambió y dibuja: capa texto + barras. Requiere frame.
  void render(gfx::Renderer& renderer, std::uint32_t screenW, std::uint32_t screenH);
  void release(gfx::Renderer& renderer);  // libera la textura (shutdown)

  hal::TextureId texture() const { return tex_; }
  std::size_t uploads() const { return uploads_; }  // subidas acumuladas (tests/F10)
  std::size_t pixelCount() const;                   // píxeles no transparentes (tests)
  std::uint32_t canvasW() const { return w_; }
  std::uint32_t canvasH() const { return h_; }

 private:
  int textScale() const;  // escala de texto según altura (2 en 270p, 3 en 540p)
  std::uint32_t w_ = 480, h_ = 270;
  std::vector<std::uint8_t> canvas_;
  hal::TextureId tex_ = hal::kInvalidTexture;
  bool dirty_ = true;
  std::size_t uploads_ = 0;
  float health_ = 1.0f;
};

}  // namespace ui
}  // namespace gta67
