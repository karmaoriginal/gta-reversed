// Tests F3: formatos + ResourceManager + StreamingManager (assets propios).
#include "mini_test.h"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <thread>

#include "gta67/core/event.h"
#include "gta67/core/log.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/res/formats.h"
#include "gta67/res/resources.h"
#include "gta67/res/streaming.h"

#ifndef GTA67_TEST_ASSETS
#error "GTA67_TEST_ASSETS no definido"
#endif

namespace {

std::vector<std::uint8_t> readFile(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  if (!f) return {};
  f.seekg(0, std::ios::end);
  const auto n = f.tellg();
  f.seekg(0, std::ios::beg);
  std::vector<std::uint8_t> b(n > 0 ? static_cast<size_t>(n) : 0);
  if (!b.empty()) f.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()));
  return b;
}

std::string asset(const std::string& n) { return std::string(GTA67_TEST_ASSETS) + "/" + n; }

}  // namespace

TEST(Res, TgaDecode) {
  gta67::res::ImageRGBA img;
  auto raw = readFile(asset("checker64.tga"));
  EXPECT_TRUE(!raw.empty());
  EXPECT_TRUE(gta67::res::decodeTGA(raw, img));
  EXPECT_EQ(img.w, 64u);
  EXPECT_EQ(img.h, 64u);
  auto px = [&](int x, int y) -> const std::uint8_t* {
    return img.px.data() + (static_cast<size_t>(y) * 64 + x) * 4;
  };
  EXPECT_EQ(px(0, 0)[0], 255);
  EXPECT_EQ(px(0, 0)[1], 0);  // damero: rojo
  EXPECT_EQ(px(8, 0)[0], 255);
  EXPECT_EQ(px(8, 0)[1], 255);  // blanco
  EXPECT_EQ(px(63, 63)[1], 0);  // (7+7)%2==0 -> rojo

  gta67::res::ImageRGBA gr;
  EXPECT_TRUE(gta67::res::decodeTGA(readFile(asset("gradient64.tga")), gr));
  EXPECT_EQ(gr.w, 64u);
  auto gx = [&](int x, int y) -> const std::uint8_t* {
    return gr.px.data() + (static_cast<size_t>(y) * 64 + x) * 4;
  };
  EXPECT_EQ(gx(0, 0)[0], 0);
  EXPECT_EQ(gx(1, 0)[0], 4);
  EXPECT_EQ(gx(0, 1)[1], 4);
  EXPECT_EQ(gx(0, 0)[2], 128);
  EXPECT_EQ(gx(0, 0)[3], 255);  // 24bpp -> alfa 255

  std::vector<std::uint8_t> trunc(raw.begin(), raw.begin() + 100);
  EXPECT_FALSE(gta67::res::decodeTGA(trunc, img));
}

TEST(Res, WavDecode) {
  gta67::res::PcmAudio au;
  EXPECT_TRUE(gta67::res::decodeWAV(readFile(asset("sine440.wav")), au));
  EXPECT_EQ(au.sampleRate, 22050u);
  EXPECT_EQ(au.channels, 1);
  EXPECT_EQ(au.samples.size(), 5512u);  // 22050 * 0.25
  EXPECT_TRUE(std::abs(au.samples[0]) < 2000);  // seno arranca ~0
  int mx = 0;
  for (auto s : au.samples) mx = std::max(mx, std::abs(s));
  EXPECT_TRUE(mx > 20000);  // amplitud 30000
  std::vector<std::uint8_t> bad = {'N', 'O', 'P', 'E'};
  EXPECT_FALSE(gta67::res::decodeWAV(bad, au));
}

TEST(Res, G67mDecode) {
  gta67::res::MeshData m;
  EXPECT_TRUE(gta67::res::decodeG67M(readFile(asset("cube.g67m")), m));
  EXPECT_EQ(m.positions.size(), 72u);  // 24 verts
  EXPECT_EQ(m.normals.size(), 72u);
  EXPECT_EQ(m.uvs.size(), 48u);
  EXPECT_EQ(m.indices.size(), 36u);
  float mn = 1e9f, mx = -1e9f;
  for (float v : m.positions) {
    mn = std::min(mn, v);
    mx = std::max(mx, v);
  }
  EXPECT_FLOAT_EQ(mn, -1.0f);
  EXPECT_FLOAT_EQ(mx, 1.0f);
  const float nx = m.normals[0], ny = m.normals[1], nz = m.normals[2];
  EXPECT_FLOAT_EQ(std::sqrt(nx * nx + ny * ny + nz * nz), 1.0f);
  std::vector<std::uint8_t> bad = {'G', '6', '7', 'X'};
  EXPECT_FALSE(gta67::res::decodeG67M(bad, m));
}

TEST(Res, Pak) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  auto s = fs.openAsset("bundle.pak");
  EXPECT_TRUE(s != nullptr);
  gta67::res::PakReader pak;
  std::string err;
  EXPECT_TRUE(pak.open(s.get(), &err));
  EXPECT_EQ(pak.count(), 5u);
  for (const char* n : {"checker64.tga", "gradient64.tga", "sine440.wav", "cube.g67m",
                        "hello.txt"}) {
    const int idx = pak.find(n);
    EXPECT_TRUE(idx >= 0);
    std::vector<std::uint8_t> blob;
    EXPECT_TRUE(pak.readFile(idx, blob));
    EXPECT_EQ(blob, readFile(asset(n)));  // idéntico al fichero suelto
  }
  EXPECT_EQ(pak.find("nope.bin"), -1);
}

TEST(Res, Manager) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::res::ResourceManager mgr(&fs);
  auto tex = mgr.loadTexture("checker64.tga");
  EXPECT_TRUE(tex != nullptr);
  EXPECT_EQ(tex->image.w, 64u);
  auto tex2 = mgr.loadTexture("checker64.tga");
  EXPECT_TRUE(tex2.get() == tex.get());  // caché: misma instancia
  auto mesh = mgr.loadMesh("cube.g67m");
  EXPECT_TRUE(mesh != nullptr && mesh->mesh.indices.size() == 36u);
  auto au = mgr.loadAudio("sine440.wav");
  EXPECT_TRUE(au != nullptr && au->audio.samples.size() == 5512u);
  auto bytes = mgr.loadBytes("hello.txt");
  EXPECT_TRUE(bytes != nullptr && bytes->bytes.size() == 18u);
  EXPECT_EQ(mgr.cachedCount(), 4u);
  EXPECT_TRUE(mgr.cachedBytes() > 0u);

  EXPECT_TRUE(mgr.loadTexture("missing.tga") == nullptr);
  EXPECT_TRUE(gta67::hasLastError());
  gta67::clearLastError();

  // Vía paquete con FS vacío (prueba la ruta pak).
  auto tmp = std::filesystem::temp_directory_path() / "gta67_empty_fs";
  std::error_code ec;
  std::filesystem::remove_all(tmp, ec);
  std::filesystem::create_directories(tmp, ec);
  gta67::platform::HostFileSystem emptyFs(tmp.string(), tmp.string());
  gta67::res::ResourceManager mgr2(&emptyFs);
  auto s = fs.openAsset("bundle.pak");
  gta67::res::PakReader pak;
  EXPECT_TRUE(pak.open(s.get()));
  mgr2.setPackage(&pak);
  auto ptex = mgr2.loadTexture("checker64.tga");
  EXPECT_TRUE(ptex != nullptr && ptex->image.w == 64u);

  mgr.unload("checker64.tga");
  EXPECT_EQ(mgr.cachedCount(), 3u);
  mgr.clear();
  EXPECT_EQ(mgr.cachedCount(), 0u);
}

TEST(Res, Streaming) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::res::ResourceManager mgr(&fs);
  gta67::EventBus bus;
  int eventsOk = 0, eventsFail = 0;
  bus.subscribe<gta67::res::ResourceStreamed>([&](const gta67::res::ResourceStreamed& e) {
    if (e.ok)
      ++eventsOk;
    else
      ++eventsFail;
  });
  gta67::res::StreamingManager sm(&mgr, &bus, 1024u * 1024u, 2);
  auto h1 = sm.requestTexture("checker64.tga");
  auto h2 = sm.requestMesh("cube.g67m");
  auto h3 = sm.requestAudio("sine440.wav");
  auto h4 = sm.requestBytes("missing.bin");
  EXPECT_NE(h1, gta67::res::kInvalidStream);

  bool done = false;
  for (int i = 0; i < 1000 && !done; ++i) {
    sm.update();
    auto st = [&](gta67::res::StreamHandle h) { return sm.state(h); };
    using gta67::res::StreamState;
    done = (st(h1) == StreamState::Ready || st(h1) == StreamState::Error) &&
           (st(h2) == StreamState::Ready || st(h2) == StreamState::Error) &&
           (st(h3) == StreamState::Ready || st(h3) == StreamState::Error) &&
           (st(h4) == StreamState::Ready || st(h4) == StreamState::Error);
    if (!done) std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }
  EXPECT_TRUE(done);
  using gta67::res::StreamState;
  EXPECT_TRUE(sm.state(h1) == StreamState::Ready);
  EXPECT_TRUE(sm.state(h2) == StreamState::Ready);
  EXPECT_TRUE(sm.state(h3) == StreamState::Ready);
  EXPECT_TRUE(sm.state(h4) == StreamState::Error);
  EXPECT_TRUE(sm.get(h1) != nullptr && sm.get(h1)->image.w == 64u);
  EXPECT_TRUE(sm.get(h4) == nullptr);
  EXPECT_TRUE(sm.usedBytes() > 0u);
  sm.update();
  EXPECT_EQ(eventsOk, 3);
  EXPECT_EQ(eventsFail, 1);
  sm.release(h1);
  sm.release(h2);
  sm.release(h3);
  sm.release(h4);
  EXPECT_EQ(sm.usedBytes(), 0u);
  EXPECT_TRUE(sm.state(h1) == StreamState::Idle);
}
