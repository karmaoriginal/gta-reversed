// Tests F9: fuente, HUD y menú.
#include "mini_test.h"

#include <string>
#include <vector>

#include "gta67/game/game.h"
#include "gta67/gfx/renderer.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/platform/host/null_graphics.h"
#include "gta67/ui/font.h"
#include "gta67/ui/hud.h"
#include "gta67/ui/menu.h"
#include "gta67/ui/touch_layout.h"

TEST(Ui, FontCoverage) {
  const std::string all = " !$%+-./0123456789:<>?ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  for (char c : all) {
    int n = 0;
    for (int y = 0; y < gta67::ui::kGlyphH; ++y)
      for (int x = 0; x < gta67::ui::kGlyphW; ++x)
        if (gta67::ui::glyphPixel(c, x, y)) ++n;
    if (c == ' ')
      EXPECT_EQ(n, 0);
    else
      EXPECT_TRUE(n > 0);
  }
  // Minúsculas => mayúsculas; desconocido => '?'.
  for (int y = 0; y < gta67::ui::kGlyphH; ++y)
    for (int x = 0; x < gta67::ui::kGlyphW; ++x) {
      EXPECT_TRUE(gta67::ui::glyphPixel('a', x, y) == gta67::ui::glyphPixel('A', x, y));
      EXPECT_TRUE(gta67::ui::glyphPixel('@', x, y) == gta67::ui::glyphPixel('?', x, y));
    }
}

TEST(Ui, FontPatterns) {
  // 'A': barra central completa, esquinas superiores vacías.
  for (int x = 0; x < 5; ++x) EXPECT_TRUE(gta67::ui::glyphPixel('A', x, 3));
  EXPECT_FALSE(gta67::ui::glyphPixel('A', 0, 0));
  EXPECT_FALSE(gta67::ui::glyphPixel('A', 4, 0));
  EXPECT_TRUE(gta67::ui::glyphPixel('A', 2, 0));
  // '0': esquinas vacías, centro lleno (cero tachado).
  EXPECT_FALSE(gta67::ui::glyphPixel('0', 0, 0));
  EXPECT_FALSE(gta67::ui::glyphPixel('0', 4, 6));
  EXPECT_TRUE(gta67::ui::glyphPixel('0', 2, 3));
  // Fuera de rango => false.
  EXPECT_FALSE(gta67::ui::glyphPixel('A', 5, 0));
  EXPECT_FALSE(gta67::ui::glyphPixel('A', 0, 7));
}

TEST(Ui, HudCanvas) {
  gta67::ui::Hud hud(96, 64);
  EXPECT_EQ(hud.pixelCount(), 0u);
  hud.text(2, 2, "HI", 0xFFFFFFFFu, 1);
  EXPECT_TRUE(hud.pixelCount() > 10u);
  hud.rect(0, 0, 4, 4, 0xFF0000FFu);
  const std::size_t n = hud.pixelCount();
  EXPECT_TRUE(n > 10u);
  // Recorte fuera del lienzo: no falla ni pinta.
  hud.text(1000, 1000, "OFF", 0xFFFFFFFFu, 2);
  EXPECT_EQ(hud.pixelCount(), n);
  hud.clear();
  EXPECT_EQ(hud.pixelCount(), 0u);
  // Widgets pintan algo.
  hud.drawStatus(1234, 3, 0.5f);
  hud.drawObjective("VE AL PARQUE");
  hud.drawSpeed(88.0f);
  hud.drawMinimap(20, 44, 15, 0.0f, {{10, 5, 0xFF0000FFu}});
  hud.drawTouchControls();
  EXPECT_TRUE(hud.pixelCount() > 100u);
}

TEST(Ui, HudRender) {
  gta67::platform::NullGraphics null;
  gta67::gfx::Renderer renderer(&null);
  EXPECT_TRUE(renderer.init(320, 240));
  gta67::ui::Hud hud(96, 64);
  hud.drawStatus(100, 0, 1.0f);
  gta67::gfx::FrameParams fp;
  fp.camera.setPerspective(60.0f, 320.0f / 240.0f, 0.1f, 100.0f);
  fp.camera.lookAt({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
  renderer.beginFrame(fp);
  hud.render(renderer, 320, 240);
  renderer.endFrame();
  EXPECT_NE(hud.texture(), gta67::hal::kInvalidTexture);
  EXPECT_EQ(renderer.stats().draws, 1u);  // una sola capa
  const gta67::hal::TextureId first = hud.texture();
  // Sin cambios no re-sube (misma textura).
  renderer.beginFrame(fp);
  hud.render(renderer, 320, 240);
  renderer.endFrame();
  EXPECT_TRUE(hud.texture() == first);
  // Con cambios sí.
  hud.drawSpeed(50.0f);
  renderer.beginFrame(fp);
  hud.render(renderer, 320, 240);
  renderer.endFrame();
  EXPECT_TRUE(hud.texture() != first);
  hud.release(renderer);
  EXPECT_TRUE(hud.texture() == gta67::hal::kInvalidTexture);
  renderer.shutdown();
}

TEST(Ui, Menu) {
  gta67::ui::Menu menu("GTA67");
  menu.setItems({"JUGAR", "MISION", "SALIR"});
  EXPECT_EQ(menu.selected(), 0);
  EXPECT_EQ(menu.update(false, true, false), -1);
  EXPECT_EQ(menu.selected(), 1);
  EXPECT_EQ(menu.update(false, true, false), -1);
  EXPECT_EQ(menu.selected(), 2);
  EXPECT_EQ(menu.update(false, true, false), -1);  // wrap
  EXPECT_EQ(menu.selected(), 0);
  EXPECT_EQ(menu.update(true, false, false), -1);
  EXPECT_EQ(menu.selected(), 2);
  EXPECT_EQ(menu.update(false, false, true), 2);  // confirma SALIR
  gta67::ui::Hud hud(160, 120);
  menu.render(hud);
  EXPECT_TRUE(hud.pixelCount() > 50u);
  gta67::ui::Menu empty;
  empty.setItems({});
  EXPECT_EQ(empty.update(false, true, true), -1);
}

TEST(Ui, GameHud) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::game::Game game(&fs, &null);
  EXPECT_TRUE(game.init(320, 240));
  EXPECT_TRUE(game.missions().start("paseo"));
  gta67::hal::PadState pad;
  game.frame(1.0f / 60.0f, pad);
  EXPECT_TRUE(game.hud().pixelCount() > 100u);  // estado+objetivo+mapa+controles
  EXPECT_NE(game.hud().texture(), gta67::hal::kInvalidTexture);
  game.shutdown();
}

TEST(Ui, TouchLayoutZones) {
  gta67::ui::TouchLayout l(480.0f, 270.0f);
  EXPECT_FLOAT_EQ(l.u(), 1.0f);
  const gta67::ui::TouchCircle st = l.stick();
  EXPECT_FLOAT_EQ(st.cx, 60.0f);
  EXPECT_FLOAT_EQ(st.cy, 200.0f);
  EXPECT_FLOAT_EQ(st.r, 34.0f);
  const gta67::ui::TouchCircle mm = l.minimap();
  EXPECT_FLOAT_EQ(mm.cx, 60.0f);
  EXPECT_FLOAT_EQ(mm.cy, 100.0f);
  EXPECT_FLOAT_EQ(mm.r, 44.0f);
  // El minimapa NO tapa los textos (el objetivo 270p termina en y=44).
  EXPECT_TRUE(mm.cy - mm.r > 44.0f);
  using gta67::ui::TouchZone;
  using gta67::ui::classifyTouch;
  EXPECT_TRUE(classifyTouch(l, 60, 200, false) == TouchZone::Stick);
  EXPECT_TRUE(classifyTouch(l, 420, 200, false) == TouchZone::Jump);
  EXPECT_TRUE(classifyTouch(l, 350, 210, false) == TouchZone::Enter);
  EXPECT_TRUE(classifyTouch(l, 355, 145, false) == TouchZone::Sprint);
  EXPECT_TRUE(classifyTouch(l, 420, 110, true) == TouchZone::Brake);
  EXPECT_TRUE(classifyTouch(l, 420, 110, false) == TouchZone::Camera);
  EXPECT_TRUE(classifyTouch(l, 60, 100, false) == TouchZone::Minimap);
  EXPECT_TRUE(classifyTouch(l, 400, 40, false) == TouchZone::Camera);
  EXPECT_TRUE(classifyTouch(l, 120, 40, false) == TouchZone::Stick);
  // Botones sin solape entre sí.
  const gta67::ui::TouchCircle b[4] = {l.btnJump(), l.btnEnter(), l.btnSprint(), l.btnBrake()};
  for (int i = 0; i < 4; ++i)
    for (int j = i + 1; j < 4; ++j) {
      const float dx = b[i].cx - b[j].cx, dy = b[i].cy - b[j].cy;
      EXPECT_TRUE(dx * dx + dy * dy > (b[i].r + b[j].r) * (b[i].r + b[j].r));
    }
}

TEST(Ui, HudResize) {
  gta67::ui::Hud hud;  // 480x270
  EXPECT_EQ(hud.canvasW(), 480u);
  EXPECT_EQ(hud.canvasH(), 270u);
  hud.resize(1170, 540);
  EXPECT_EQ(hud.canvasW(), 1170u);
  EXPECT_EQ(hud.canvasH(), 540u);
  EXPECT_EQ(hud.pixelCount(), 0u);
  hud.drawStatus(1234, 0, 1.0f);
  hud.drawObjective("VE A LA AVENIDA");
  hud.drawMinimap(120, 200, 88, 0.0f, {});
  gta67::hal::PadState pad;
  pad.leftX = 0.5f;
  pad.leftY = -0.5f;
  pad.jump = true;
  hud.drawTouchControls(pad, true);
  EXPECT_TRUE(hud.pixelCount() > 500u);
  hud.resize(0, 0);  // no falla
  EXPECT_EQ(hud.canvasW(), 1u);
  EXPECT_EQ(hud.canvasH(), 1u);
}
