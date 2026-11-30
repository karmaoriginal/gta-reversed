#pragma once

// Backend de audio nulo: registra llamadas para tests (sin sonido).

#include <vector>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class NullAudio : public hal::IAudioBackend {
 public:
  struct Played {
    std::size_t samples = 0;
    hal::PlayParams params;
  };

  struct ParamSet {
    hal::VoiceId voice = hal::kInvalidVoice;
    float volume = 0.0f, pitch = 0.0f;
  };

  bool init(const hal::AudioSpec& spec) override;
  hal::VoiceId playPcm(std::span<const std::int16_t> pcm, const hal::PlayParams& p) override;
  void setVoiceParams(hal::VoiceId v, float volume, float pitch) override;
  void stop(hal::VoiceId v) override;
  void stopAll() override;
  void setListener(const math::Vec3f& pos, const math::Vec3f& fwd,
                   const math::Vec3f& up) override;
  void update() override;
  void shutdown() override;

  const std::vector<Played>& played() const { return played_; }
  const std::vector<ParamSet>& paramSets() const { return paramSets_; }
  int stops() const { return stops_; }
  bool initialized() const { return initialized_; }

 private:
  hal::AudioSpec spec_{};
  std::vector<Played> played_;
  std::vector<ParamSet> paramSets_;
  hal::VoiceId next_voice_ = 1;
  int stops_ = 0;
  bool initialized_ = false;
};

}  // namespace platform
}  // namespace gta67
