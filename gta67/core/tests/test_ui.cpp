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
