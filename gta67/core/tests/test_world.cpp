// Tests F5: sectores, primitivas, mundo procedural + streaming + render.
#include "mini_test.h"

#include <chrono>
#include <cmath>
#include <thread>

#include "gta67/core/event.h"
#include "gta67/gfx/renderer.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/platform/host/null_graphics.h"
#include "gta67/res/resources.h"
#include "gta67/res/streaming.h"
#include "gta67/world/prims.h"
#include "gta67/world/sector.h"
#include "gta67/world/world.h"

using gta67::math::Vec3f;

TEST(World, SectorMath) {
  using gta67::world::sectorOf;
  using gta67::world::SectorCoord;
  EXPECT_TRUE((sectorOf({0, 0, 0}) == SectorCoord{0, 0}));
  EXPECT_TRUE((sectorOf({127.9f, 0, 0}) == SectorCoord{0, 0}));
  EXPECT_TRUE((sectorOf({128.0f, 0, 0}) == SectorCoord{1, 0}));
  EXPECT_TRUE((sectorOf({-0.1f, 0, -0.1f}) == SectorCoord{-1, -1}));
  EXPECT_TRUE((sectorOf({-128.0f, 0, 0}) == SectorCoord{-1, 0}));
  EXPECT_TRUE((sectorOf({-128.1f, 0, 0}) == SectorCoord{-2, 0}));
  const Vec3f o = gta67::world::sectorOrigin({2, -1});
  EXPECT_FLOAT_EQ(o.x, 256.0f);
  EXPECT_FLOAT_EQ(o.z, -128.0f);
  EXPECT_EQ(gta67::world::sectorChebyshev({0, 0}, {1, 1}), 1);
  EXPECT_EQ(gta67::world::sectorChebyshev({0, 0}, {-2, 1}), 2);
}

TEST(World, Prims) {
  auto b = gta67::world::makeBoxMesh(2.0f, 4.0f, 6.0f);
  EXPECT_EQ(b.positions.size(), 72u);
  EXPECT_EQ(b.normals.size(), 72u);
  EXPECT_EQ(b.uvs.size(), 48u);
  EXPECT_EQ(b.indices.size(), 36u);
  float mnx = 1e9f, mxx = -1e9f, mny = 1e9f, mxy = -1e9f, mnz = 1e9f, mxz = -1e9f;
  for (std::size_t i = 0; i < b.positions.size(); i += 3) {
    mnx = std::min(mnx, b.positions[i]);
    mxx = std::max(mxx, b.positions[i]);
    mny = std::min(mny, b.positions[i + 1]);
    mxy = std::max(mxy, b.positions[i + 1]);
    mnz = std::min(mnz, b.positions[i + 2]);
    mxz = std::max(mxz, b.positions[i + 2]);
  }
  EXPECT_FLOAT_EQ(mnx, -1.0f);
  EXPECT_FLOAT_EQ(mxx, 1.0f);
  EXPECT_FLOAT_EQ(mny, 0.0f);
  EXPECT_FLOAT_EQ(mxy, 4.0f);
  EXPECT_FLOAT_EQ(mnz, -3.0f);
  EXPECT_FLOAT_EQ(mxz, 3.0f);
  for (std::size_t i = 0; i < b.normals.size(); i += 3) {
    const float n = b.normals[i], m = b.normals[i + 1], l = b.normals[i + 2];
    EXPECT_FLOAT_EQ(std::sqrt(n * n + m * m + l * l), 1.0f);
  }
}

namespace {
struct Fixture {
  gta67::platform::HostFileSystem fs{GTA67_TEST_ASSETS, GTA67_TEST_ASSETS};
  gta67::res::ResourceManager res{&fs};
  gta67::EventBus bus;
  gta67::res::StreamingManager sm{&res, &bus, 64u * 1024u * 1024u, 1};
  gta67::world::World world{&res, &sm};
};
}  // namespace

TEST(World, Window) {
  Fixture f;
  f.world.update({0, 0, 0});
  EXPECT_EQ(f.world.sectorCount(), 9u);
  EXPECT_TRUE(f.world.hasSector({0, 0}));
  EXPECT_TRUE(f.world.objectCount() >= 9u);  // al menos el suelo por sector
  f.world.update({2000, 0, 0});              // sector (15,0): ventana nueva
  EXPECT_EQ(f.world.sectorCount(), 9u);
  EXPECT_FALSE(f.world.hasSector({0, 0}));
  EXPECT_TRUE(f.world.hasSector({15, 0}));
  f.world.setLoadRadius(0);
  f.world.update({2000, 0, 0});
  EXPECT_EQ(f.world.sectorCount(), 1u);
}

TEST(World, Determinism) {
  Fixture a, b;
  a.world.update({64, 0, -300});
  b.world.update({64, 0, -300});
  EXPECT_EQ(a.world.objectCount(), b.world.objectCount());
  // Reconstruir tras salir y volver da lo mismo.
  a.world.update({5000, 0, 5000});
  a.world.update({64, 0, -300});
  EXPECT_EQ(a.world.objectCount(), b.world.objectCount());
}

TEST(World, StreamingAndRender) {
  Fixture f;
  f.world.update({0, 0, 0});
  bool ready = false;
  for (int i = 0; i < 400 && !ready; ++i) {
    f.world.update({0, 0, 0});
    ready = f.world.landmarkReady();
    if (!ready) std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  EXPECT_TRUE(ready);
  EXPECT_TRUE(f.sm.usedBytes() > 0u);

  gta67::platform::NullGraphics null;
  gta67::gfx::Renderer renderer(&null);
  EXPECT_TRUE(renderer.init(640, 480));
  gta67::gfx::FrameParams fp;
  fp.camera.setPerspective(70.0f, 640.0f / 480.0f, 0.5f, 2000.0f);
  fp.camera.lookAt({64, 120, 220}, {64, 0, 64}, {0, 1, 0});
  gta67::gfx::Material mat;
  renderer.beginFrame(fp);
  f.world.render(renderer, mat, {64, 120, 220});
  renderer.endFrame();
  EXPECT_TRUE(renderer.stats().draws > 9u);  // suelos + edificios + hito
  EXPECT_TRUE(renderer.stats().triangles > 0u);
  EXPECT_EQ(renderer.deviceStats().drawCalls, renderer.stats().draws);

  // Al alejarse, el streaming libera el hito.
  f.world.update({9000, 0, 9000});
  EXPECT_EQ(f.sm.usedBytes(), 0u);
  EXPECT_FALSE(f.world.landmarkReady());
}

TEST(World, StreetDetails) {
  Fixture f;
  f.world.update({0, 0, 0});
  // Por sector: 1 suelo + 4 líneas viales + 2 por parcela ocupada (>= 5).
  EXPECT_TRUE(f.world.objectCount() >= 45u);
  // La paleta tiene fachadas distintas entre sí.
  const gta67::world::WorldPalette& pal = f.world.palette();
  const auto& a = pal.facade[0].albedo;
  const auto& b = pal.facade[1].albedo;
  EXPECT_TRUE(a.x != b.x || a.y != b.y || a.z != b.z);
}
