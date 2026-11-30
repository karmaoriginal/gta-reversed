// Tests F10: presupuesto de draws, LOD y throttle del HUD.
#include "mini_test.h"

#include "gta67/core/event.h"
#include "gta67/game/game.h"
#include "gta67/gfx/renderer.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/platform/host/null_graphics.h"
#include "gta67/res/resources.h"
#include "gta67/res/streaming.h"
#include "gta67/world/prims.h"
#include "gta67/world/world.h"

TEST(Perf, DrawBudget) {
  gta67::platform::NullGraphics null;
  gta67::gfx::Renderer renderer(&null);
  EXPECT_TRUE(renderer.init(320, 240));
  gta67::gfx::FrameParams fp;
  fp.camera.setPerspective(60.0f, 320.0f / 240.0f, 0.1f, 100.0f);
  fp.camera.lookAt({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
  auto box = gta67::world::makeBoxMesh(1, 1, 1);
  gta67::gfx::Material mat;
  const auto ident = gta67::math::Mat4f::identity();

  renderer.setMaxDraws(2);
  renderer.beginFrame(fp);
  EXPECT_TRUE(renderer.drawMesh(box, mat, ident));  // 1
  EXPECT_TRUE(renderer.drawMesh(box, mat, ident));  // 2
  EXPECT_TRUE(renderer.drawMesh(box, mat, ident));  // skipped
  EXPECT_TRUE(renderer.drawSky());                  // skipped
  EXPECT_TRUE(renderer.drawQuad2D(0, 0, 10, 10, 0xFFFFFFFFu));  // exento
  EXPECT_TRUE(renderer.drawQuad2D(0, 0, 10, 10, 0xFFFFFFFFu));  // exento
  renderer.endFrame();
  EXPECT_EQ(renderer.stats().draws, 4u);  // 2 mallas + 2 quads HUD
  EXPECT_EQ(renderer.stats().skipped, 2u);
  EXPECT_EQ(renderer.deviceStats().drawCalls, 4u);

  renderer.setMaxDraws(0);  // ilimitado
  renderer.beginFrame(fp);
  EXPECT_TRUE(renderer.drawMesh(box, mat, ident));
  EXPECT_TRUE(renderer.drawMesh(box, mat, ident));
  EXPECT_TRUE(renderer.drawMesh(box, mat, ident));
  renderer.endFrame();
  EXPECT_EQ(renderer.stats().draws, 3u);
  EXPECT_EQ(renderer.stats().skipped, 0u);
  renderer.shutdown();
}

TEST(Perf, Lod) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::res::ResourceManager res(&fs);
  gta67::EventBus bus;
  gta67::res::StreamingManager sm(&res, &bus, 64u * 1024u * 1024u, 1);
  gta67::world::World world(&res, &sm);
  world.update({64, 0, 64});
  gta67::platform::NullGraphics null;
  gta67::gfx::Renderer renderer(&null);
  EXPECT_TRUE(renderer.init(640, 480));
  gta67::gfx::FrameParams fp;
  fp.camera.setPerspective(70.0f, 640.0f / 480.0f, 0.5f, 2000.0f);
  fp.camera.lookAt({64, 120, 220}, {64, 0, 64}, {0, 1, 0});
  gta67::gfx::Material mat;

  world.setRenderDistance(0);  // infinito
  renderer.beginFrame(fp);
  world.render(renderer, mat, {64, 0, 64});
  renderer.endFrame();
  const std::uint32_t full = renderer.stats().draws;
  EXPECT_EQ(world.lastLodSkipped(), 0u);
  EXPECT_TRUE(full > 9u);

  world.setRenderDistance(50.0f);
  renderer.beginFrame(fp);
  world.render(renderer, mat, {64, 0, 64});
  renderer.endFrame();
  const std::uint32_t near = renderer.stats().draws;
  EXPECT_TRUE(world.lastLodSkipped() > 0u);
  EXPECT_TRUE(near < full);
  EXPECT_TRUE(near >= 1u);  // los suelos cercanos siguen
  renderer.shutdown();
}

TEST(Perf, HudThrottle) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::game::Game game(&fs, &null);
  EXPECT_TRUE(game.init(320, 240));
  gta67::hal::PadState pad;
  for (int i = 0; i < 30; ++i) game.frame(1.0f / 60.0f, pad);  // 0.5 s
  EXPECT_TRUE(game.hud().pixelCount() > 100u);  // se dibujó
  EXPECT_TRUE(game.hud().uploads() <= 10u);     // ~8 a 15 Hz, no 30
  EXPECT_TRUE(game.hud().uploads() >= 1u);
  game.shutdown();
}
