#include "mini_test.h"

#include <filesystem>
#include <fstream>

#include "gta67/core/log.h"
#include "gta67/platform/host/host_clock.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/platform/host/null_audio.h"
#include "gta67/platform/host/null_graphics.h"
#include "gta67/platform/host/script_input.h"

namespace {
std::string tempRoot() {
  auto p = std::filesystem::temp_directory_path() / "gta67_test_fs";
  std::error_code ec;
  std::filesystem::remove_all(p, ec);
  std::filesystem::create_directories(p / "assets", ec);
  std::filesystem::create_directories(p / "user", ec);
  return p.string();
}
}  // namespace

TEST(Platform, FileSystemRoundtrip) {
  const std::string root = tempRoot();
  {
    std::ofstream f(root + "/assets/hello.txt", std::ios::binary);
    f << "hola-gta67";
  }
  gta67::platform::HostFileSystem fs(root + "/assets", root + "/user");
  auto a = fs.openAsset("hello.txt");
  EXPECT_TRUE(a != nullptr);
  char buf[16] = {};
  EXPECT_EQ(a->read(buf, 10), 10u);
  EXPECT_EQ(std::string(buf, 10), "hola-gta67");
  EXPECT_EQ(a->write("x", 1), 0u);  // RO
  EXPECT_TRUE(fs.openAsset("nope.txt") == nullptr);

  auto u = fs.openUserFile("save.bin", true);
  EXPECT_TRUE(u != nullptr);
  EXPECT_EQ(u->write("DATA", 4), 4u);
  u.reset();  // flush al cerrar
  auto u2 = fs.openUserFile("save.bin", false);
  EXPECT_TRUE(u2 != nullptr);
  char buf2[8] = {};
  EXPECT_EQ(u2->read(buf2, 4), 4u);
  EXPECT_EQ(std::string(buf2, 4), "DATA");
  EXPECT_TRUE(fs.openUserFile("missing.bin", false) == nullptr);
}

TEST(Platform, ClockMonotonic) {
  gta67::platform::HostClock c;
  auto t1 = c.nowNanos();
  auto t2 = c.nowNanos();
  EXPECT_TRUE(t2 >= t1);
}

TEST(Platform, NullAudioRecords) {
  gta67::platform::NullAudio au;
  EXPECT_TRUE(au.init({44100, 2}));
  std::int16_t pcm[8] = {};
  gta67::hal::PlayParams p;
  p.volume = 0.5f;
  auto v = au.playPcm({pcm, 8}, p);
  EXPECT_NE(v, gta67::hal::kInvalidVoice);
  EXPECT_EQ(au.played().size(), 1u);
  EXPECT_FLOAT_EQ(au.played()[0].params.volume, 0.5f);
  au.stop(v);
  EXPECT_EQ(au.stops(), 1);
  au.shutdown();
  EXPECT_FALSE(au.initialized());
}

TEST(Platform, NullGraphicsValidates) {
  using gta67::math::Mat4f;
  gta67::platform::NullGraphics g;
  EXPECT_TRUE(g.init(800, 600));
  std::uint8_t px[4 * 2 * 2] = {};
  auto tex = g.createTexture2D(2, 2, gta67::hal::TextureFormat::Rgba8, {px, sizeof(px)});
  EXPECT_NE(tex, gta67::hal::kInvalidTexture);
  EXPECT_TRUE(g.createTexture2D(2, 2, gta67::hal::TextureFormat::Rgba8, {px, 3}) ==
              gta67::hal::kInvalidTexture);

  g.beginFrame();
  const float pos[9] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
  const float nrm[9] = {0, 0, 1, 0, 0, 1, 0, 0, 1};
  const float uv[6] = {0, 0, 1, 0, 0, 1};
  const std::uint8_t col[12] = {};
  const std::uint32_t idx[3] = {0, 1, 2};
  const gta67::hal::MaterialState ms;
  g.drawIndexed({pos, 9}, {nrm, 9}, {uv, 6}, {col, 12}, {idx, 3}, tex, Mat4f::identity(),
                ms, gta67::hal::DrawMode::Lit);
  EXPECT_EQ(g.stats().drawCalls, 1u);
  EXPECT_EQ(g.stats().triangles, 1u);
  EXPECT_TRUE(g.lastMode() == gta67::hal::DrawMode::Lit);
  // Dibujo inválido: no cuenta y registra error.
  g.drawIndexed({pos, 9}, {nrm, 9}, {uv, 4}, {col, 12}, {idx, 3}, tex, Mat4f::identity(),
                ms, gta67::hal::DrawMode::Lit);
  EXPECT_EQ(g.stats().drawCalls, 1u);
  EXPECT_TRUE(gta67::hasLastError());
  gta67::clearLastError();
  // Lit sin normales: error; Unlit sin normales: ok.
  g.drawIndexed({pos, 9}, {}, {uv, 6}, {col, 12}, {idx, 3}, tex, Mat4f::identity(), ms,
                gta67::hal::DrawMode::Lit);
  EXPECT_TRUE(gta67::hasLastError());
  gta67::clearLastError();
  g.drawIndexed({pos, 9}, {}, {uv, 6}, {col, 12}, {idx, 3}, tex, Mat4f::identity(), ms,
                gta67::hal::DrawMode::Unlit);
  EXPECT_EQ(g.stats().drawCalls, 2u);
  EXPECT_TRUE(g.lastMode() == gta67::hal::DrawMode::Unlit);
  g.endFrame();
  EXPECT_EQ(g.frames(), 1u);
  g.shutdown();
}

TEST(Platform, ScriptInputSequence) {
  gta67::platform::ScriptInput in;
  gta67::hal::PadState p1, p2;
  gta67::hal::SystemKeys s;
  in.poll(p1, p2, s);
  EXPECT_FALSE(p1.jump);  // vacío -> neutro
  gta67::hal::PadState f1;
  f1.leftX = 1.0f;
  f1.jump = true;
  gta67::hal::PadState f2;
  f2.fire = true;
  in.push(f1);
  in.push(f2);
  in.poll(p1, p2, s);
  EXPECT_FLOAT_EQ(p1.leftX, 1.0f);
  EXPECT_TRUE(p1.jump);
  in.poll(p1, p2, s);
  EXPECT_TRUE(p1.fire);
  in.poll(p1, p2, s);  // retiene último
  EXPECT_TRUE(p1.fire);
  EXPECT_EQ(in.remaining(), 1u);
}
