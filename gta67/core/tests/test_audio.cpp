#include "mini_test.h"

#include <cstdint>
#include <vector>

#include "gta67/audio/mixer.h"
#include "gta67/audio/synth.h"

using gta67::audio::Mixer;
using gta67::hal::PlayParams;

namespace {
std::vector<std::int16_t> renderTo(Mixer& m, std::size_t frames, std::uint16_t ch = 2) {
  std::vector<std::int16_t> out(frames * ch, 0);
  m.render(out);
  return out;
}
}  // namespace

TEST(Audio, SilenceNoVoices) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  auto out = renderTo(m, 8);
  for (auto s : out) EXPECT_EQ(s, 0);
  EXPECT_EQ(m.voiceCount(), 0u);
}

TEST(Audio, Passthrough) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  const std::int16_t pcm[] = {1000, -1000, 2000, -2000, 3000, -3000};
  PlayParams p;
  EXPECT_NE(m.play(pcm, p), gta67::hal::kInvalidVoice);
  auto out = renderTo(m, 3);
  for (int i = 0; i < 6; ++i) EXPECT_EQ(out[static_cast<std::size_t>(i)], pcm[i]);
  EXPECT_EQ(m.voiceCount(), 0u);  // one-shot purgada
}

TEST(Audio, VolumeAndPitch) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  const std::int16_t pcm[] = {1000, 1000, 3000, 3000, 5000, 5000};
  PlayParams p;
  p.volume = 0.5f;
  p.pitch = 2.0f;
  m.play(pcm, p);
  auto out = renderTo(m, 2);  // cursores 0 y 2
  EXPECT_EQ(out[0], 500);
  EXPECT_EQ(out[1], 500);
  EXPECT_EQ(out[2], 2500);
  EXPECT_EQ(out[3], 2500);
}

TEST(Audio, PitchHalfInterpolates) {
  Mixer m;
  EXPECT_TRUE(m.init(22050, 2));
  const std::int16_t pcm[] = {0, 0, 2000, 2000};
  PlayParams p;
  p.pitch = 0.5f;
  m.play(pcm, p);
  auto out = renderTo(m, 2);  // cursor 0.0 y 0.5
  EXPECT_EQ(out[0], 0);
  EXPECT_EQ(out[2], 1000);
  EXPECT_EQ(out[3], 1000);
}

TEST(Audio, LoopWraps) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  const std::int16_t pcm[] = {100, 100, 200, 200};
  PlayParams p;
  p.loop = true;
  m.play(pcm, p);
  auto out = renderTo(m, 5);
  const std::int16_t want[] = {100, 100, 200, 200, 100, 100, 200, 200, 100, 100};
  for (int i = 0; i < 10; ++i) EXPECT_EQ(out[static_cast<std::size_t>(i)], want[i]);
  EXPECT_EQ(m.voiceCount(), 1u);
}

TEST(Audio, StopAndStopAll) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  const std::int16_t pcm[] = {1000, 1000};
  PlayParams p;
  p.loop = true;
  const auto v1 = m.play(pcm, p);
  const auto v2 = m.play(pcm, p);
  EXPECT_NE(v1, v2);
  m.stop(v1);
  EXPECT_EQ(m.voiceCount(), 1u);
  auto out = renderTo(m, 1);
  EXPECT_EQ(out[0], 1000);
  m.stopAll();
  EXPECT_EQ(m.voiceCount(), 0u);
  out = renderTo(m, 1);
  EXPECT_EQ(out[0], 0);
}

TEST(Audio, Clamp) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  const std::int16_t hi[] = {30000, 30000};
  const std::int16_t lo[] = {-30000, -30000};
  PlayParams p;
  m.play(hi, p);
  m.play(hi, p);
  auto out = renderTo(m, 1);
  EXPECT_EQ(out[0], 32767);
  EXPECT_EQ(out[1], 32767);
  m.play(lo, p);
  m.play(lo, p);
  out = renderTo(m, 1);
  EXPECT_EQ(out[0], -32768);
  EXPECT_EQ(out[1], -32768);
}

TEST(Audio, PositionalPanRight) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  m.setListener({0, 0, 0}, {0, 0, -1}, {0, 1, 0});
  const std::int16_t pcm[] = {1000, 1000};
  PlayParams p;
  p.positional = true;
  p.position = {10, 0, 0};  // a la derecha, justo en minDist
  p.minDist = 10.0f;
  p.maxDist = 20.0f;
  m.play(pcm, p);
  auto out = renderTo(m, 1);
  EXPECT_EQ(out[0], 0);     // L cancelado (pan=1)
  EXPECT_EQ(out[1], 1000);  // R pleno (att=1)
}

TEST(Audio, PositionalBeyondMaxIsSilent) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  m.setListener({0, 0, 0}, {0, 0, -1}, {0, 1, 0});
  const std::int16_t pcm[] = {2000, 2000};
  PlayParams p;
  p.positional = true;
  p.position = {0, 0, -50};
  p.minDist = 5.0f;
  p.maxDist = 20.0f;
  m.play(pcm, p);
  auto out = renderTo(m, 1);
  EXPECT_EQ(out[0], 0);
  EXPECT_EQ(out[1], 0);
}

TEST(Audio, InvalidParams) {
  Mixer m;
  EXPECT_TRUE(!m.init(0, 2));
  EXPECT_TRUE(!m.init(44100, 0));
  EXPECT_TRUE(!m.init(44100, 3));
  EXPECT_TRUE(m.init(44100, 2));
  EXPECT_TRUE(m.init(0, 2));  // ya inicializado: no-op que devuelve true
  PlayParams p;
  const std::int16_t empty[] = {0};  // placeholder, span vacío abajo
  EXPECT_EQ(m.play({empty, 0}, p), gta67::hal::kInvalidVoice);
  const std::int16_t odd[] = {1, 2, 3};  // 3 muestras, estéreo => inválido
  EXPECT_EQ(m.play(odd, p), gta67::hal::kInvalidVoice);
  const std::int16_t ok[] = {1, 2};
  p.pitch = 0.0f;
  EXPECT_EQ(m.play(ok, p), gta67::hal::kInvalidVoice);
}

TEST(Audio, Deterministic) {
  const std::int16_t a[] = {100, 200, 300, 400, 500, 600};
  const std::int16_t b[] = {-50, -60};
  auto run = [&]() {
    Mixer m;
    m.init(44100, 2);
    PlayParams p;
    m.play(a, p);
    p.loop = true;
    p.volume = 0.25f;
    m.play(b, p);
    return renderTo(m, 64);
  };
  EXPECT_TRUE(run() == run());
}

TEST(Audio, Mono) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 1));
  const std::int16_t pcm[] = {700, 900};
  PlayParams p;
  m.play(pcm, p);
  auto out = renderTo(m, 2, 1);
  EXPECT_EQ(out[0], 700);
  EXPECT_EQ(out[1], 900);
}

TEST(Audio, SynthPrimitives) {
  using namespace gta67::audio;
  std::vector<std::int16_t> s;
  sineMono(s, 440.0f, 22050, 64, 0.5f);
  EXPECT_EQ(s.size(), 64u);
  EXPECT_EQ(s[0], 0);  // fase inicial 0
  EXPECT_TRUE(s[8] > 1000 && s[8] < 17000);
  std::vector<std::int16_t> q;
  squareMono(q, 220.0f, 22050, 64, 0.5f);
  EXPECT_EQ(q[0], static_cast<std::int16_t>(0.5f * 32767.0f));
  EXPECT_TRUE(q[60] == q[0] || q[60] == -q[0]);
  std::vector<std::int16_t> n1, n2, n3;
  noiseMono(n1, 32, 0.5f, 7);
  noiseMono(n2, 32, 0.5f, 7);
  noiseMono(n3, 32, 0.5f, 8);
  EXPECT_TRUE(n1 == n2);   // determinista
  EXPECT_TRUE(n1 != n3);   // la seed importa
  fadeMono(n1, 4);
  EXPECT_EQ(n1[0], 0);  // fade-in empieza en silencio
}

TEST(Audio, SynthSounds) {
  using namespace gta67::audio;
  const auto chime = makeChime(22050, 2);
  const auto blip = makeBlip(22050, 2);
  const auto eng = makeEngineLoop(22050, 2);
  EXPECT_EQ(chime.size() % 2u, 0u);
  EXPECT_EQ(blip.size(), static_cast<std::size_t>(0.12f * 22050) * 2u);
  EXPECT_EQ(eng.size(), static_cast<std::size_t>(22050 / 4) * 2u);
  EXPECT_EQ(chime[0], 0);
  EXPECT_EQ(chime[1], 0);
  bool audible = false;
  for (auto v : eng)
    if (v > 1000 || v < -1000) audible = true;
  EXPECT_TRUE(audible);
  EXPECT_TRUE(makeChime(22050, 2) == chime);  // determinista
}

TEST(Audio, SetParamsMidVoice) {
  Mixer m;
  EXPECT_TRUE(m.init(44100, 2));
  const std::int16_t pcm[] = {10, 10, 20, 20, 30, 30, 40, 40};
  PlayParams p;
  p.loop = true;
  const auto v = m.play(pcm, p);
  auto out = renderTo(m, 1);
  EXPECT_EQ(out[0], 10);
  m.setParams(v, 1.0f, 2.0f);  // cursor 1 -> salta a idx 1 y 3
  out = renderTo(m, 2);
  EXPECT_EQ(out[0], 20);
  EXPECT_EQ(out[2], 40);
  m.setParams(v, 0.5f, 1.0f);  // cursor 5 -> idx 1 (loop), volumen mitad
  out = renderTo(m, 1);
  EXPECT_EQ(out[0], 10);
  m.setParams(v, 1.0f, 0.0f);  // pitch inválido: se ignora
  m.setParams(9999, 1.0f, 1.0f);  // voz inexistente: sin efecto
  out = renderTo(m, 1);
  EXPECT_EQ(out[0], 15);  // cursor 6 -> idx 2 (30 x 0.5), params intactos
}
