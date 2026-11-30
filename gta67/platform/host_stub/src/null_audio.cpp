#include "gta67/platform/host/null_audio.h"

namespace gta67 {
namespace platform {

bool NullAudio::init(const hal::AudioSpec& spec) {
  spec_ = spec;
  initialized_ = true;
  return true;
}

hal::VoiceId NullAudio::playPcm(std::span<const std::int16_t> pcm, const hal::PlayParams& p) {
  if (!initialized_ || pcm.empty()) return hal::kInvalidVoice;
  played_.push_back(Played{pcm.size(), p});
  return next_voice_++;
}

void NullAudio::setVoiceParams(hal::VoiceId v, float volume, float pitch) {
  paramSets_.push_back(ParamSet{v, volume, pitch});
}

void NullAudio::stop(hal::VoiceId v) {
  (void)v;
  ++stops_;
}

void NullAudio::stopAll() { ++stops_; }

void NullAudio::setListener(const math::Vec3f& pos, const math::Vec3f& fwd, const math::Vec3f& up) {
  (void)pos;
  (void)fwd;
  (void)up;
}

void NullAudio::update() {}

void NullAudio::shutdown() { initialized_ = false; }

}  // namespace platform
}  // namespace gta67
