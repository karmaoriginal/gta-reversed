#include "mini_test.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

#include "gta67/platform/host/file_audio.h"
#include "gta67/res/formats.h"

namespace {
std::string tempWav(const char* name) {
  auto p = std::filesystem::temp_directory_path() / "gta67_test_audio";
  std::error_code ec;
  std::filesystem::create_directories(p, ec);
  return (p / name).string();
}

std::vector<std::uint8_t> readFile(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(f), {});
}
}  // namespace

TEST(AudioSink, EncodeDecodeRoundtrip) {
  const std::int16_t pcm[] = {0, 1, -1, 32767, -32768, 12345, -12345, 256};
  std::vector<std::uint8_t> wav;
  EXPECT_TRUE(gta67::res::encodeWAV(pcm, 44100, 2, wav));
  EXPECT_EQ(wav.size(), 44u + sizeof(pcm));
  gta67::res::PcmAudio back;
  EXPECT_TRUE(gta67::res::decodeWAV(wav, back));
  EXPECT_EQ(back.sampleRate, 44100u);
  EXPECT_EQ(back.channels, 2);
  EXPECT_TRUE(back.samples == std::vector<std::int16_t>(std::begin(pcm), std::end(pcm)));
}

TEST(AudioSink, EncodeRejectsBadParams) {
  const std::int16_t pcm[] = {1, 2, 3};
  std::vector<std::uint8_t> wav;
  std::string err;
  EXPECT_TRUE(!gta67::res::encodeWAV(pcm, 44100, 2, wav, &err));  // 3 muestras / estéreo
  EXPECT_TRUE(!err.empty());
  EXPECT_TRUE(!gta67::res::encodeWAV(pcm, 0, 1, wav));
  EXPECT_TRUE(!gta67::res::encodeWAV(pcm, 44100, 0, wav));
}

TEST(AudioSink, FileAudioRendersAndSaves) {
  gta67::platform::FileAudio au;
  EXPECT_TRUE(au.init({44100, 2}));
  // Tono constante 1000 en L, -1000 en R, 128 frames en loop.
  std::vector<std::int16_t> tone(128 * 2);
  for (int i = 0; i < 128; ++i) {
    tone[static_cast<std::size_t>(i) * 2 + 0] = 1000;
    tone[static_cast<std::size_t>(i) * 2 + 1] = -1000;
  }
  gta67::hal::PlayParams p;
  p.loop = true;
  EXPECT_NE(au.playPcm(tone, p), gta67::hal::kInvalidVoice);
  au.update();
  au.update();
  EXPECT_EQ(au.renderedFrames(), 2u * gta67::platform::FileAudio::kBlockFrames);
  for (auto s : au.rendered()) EXPECT_TRUE(s == 1000 || s == -1000);
  const std::string path = tempWav("render.wav");
  EXPECT_TRUE(au.saveWav(path));
  gta67::res::PcmAudio back;
  EXPECT_TRUE(gta67::res::decodeWAV(readFile(path), back));
  EXPECT_EQ(back.sampleRate, 44100u);
  EXPECT_TRUE(back.samples == au.rendered());
}

TEST(AudioSink, SilenceWithoutVoices) {
  gta67::platform::FileAudio au;
  EXPECT_TRUE(au.init({22050, 1}));
  au.update();
  EXPECT_EQ(au.renderedFrames(), gta67::platform::FileAudio::kBlockFrames);
  for (auto s : au.rendered()) EXPECT_EQ(s, 0);
}
