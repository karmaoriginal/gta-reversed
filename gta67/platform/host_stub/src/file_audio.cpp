#include "gta67/platform/host/file_audio.h"

#include <fstream>

#include "gta67/res/formats.h"

namespace gta67 {
namespace platform {

bool FileAudio::init(const hal::AudioSpec& spec) {
  if (initialized_) return true;
  if (!mixer_.init(spec.sampleRate, spec.channels)) return false;
  spec_ = spec;
  initialized_ = true;
  return true;
}

hal::VoiceId FileAudio::playPcm(std::span<const std::int16_t> pcm, const hal::PlayParams& p) {
  if (!initialized_) return hal::kInvalidVoice;
  return mixer_.play(pcm, p);
}

void FileAudio::setVoiceParams(hal::VoiceId v, float volume, float pitch) {
  mixer_.setParams(v, volume, pitch);
}

void FileAudio::stop(hal::VoiceId v) { mixer_.stop(v); }

void FileAudio::stopAll() { mixer_.stopAll(); }

void FileAudio::setListener(const math::Vec3f& pos, const math::Vec3f& fwd, const math::Vec3f& up) {
  mixer_.setListener(pos, fwd, up);
}

void FileAudio::update() {
  if (!initialized_) return;
  std::vector<std::int16_t> block(kBlockFrames * spec_.channels, 0);
  mixer_.render(block);
  rendered_.insert(rendered_.end(), block.begin(), block.end());
}

void FileAudio::shutdown() {
  mixer_.stopAll();
  initialized_ = false;
}

bool FileAudio::saveWav(const std::string& path, std::string* err) const {
  std::vector<std::uint8_t> wav;
  if (!res::encodeWAV(rendered_, spec_.sampleRate, spec_.channels, wav, err)) return false;
  std::ofstream f(path, std::ios::binary | std::ios::trunc);
  if (!f) {
    if (err) *err = "wav: cannot open " + path;
    return false;
  }
  f.write(reinterpret_cast<const char*>(wav.data()), static_cast<std::streamsize>(wav.size()));
  if (!f) {
    if (err) *err = "wav: write failed " + path;
    return false;
  }
  return true;
}

std::size_t FileAudio::renderedFrames() const {
  return spec_.channels == 0 ? 0 : rendered_.size() / spec_.channels;
}

}  // namespace platform
}  // namespace gta67
