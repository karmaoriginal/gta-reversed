#pragma once

// Backend de audio a fichero (host/tests): mezcla con audio::Mixer y vuelca
// a WAV. `update()` renderiza un bloque fijo (512 frames) y lo acumula;
// `saveWav(path)` escribe todo lo acumulado. Determinista.

#include <cstdint>
#include <string>
#include <vector>

#include "gta67/audio/mixer.h"
#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class FileAudio : public hal::IAudioBackend {
 public:
  static constexpr std::uint32_t kBlockFrames = 512;

  bool init(const hal::AudioSpec& spec) override;
  hal::VoiceId playPcm(std::span<const std::int16_t> pcm, const hal::PlayParams& p) override;
  void setVoiceParams(hal::VoiceId v, float volume, float pitch) override;
  void stop(hal::VoiceId v) override;
  void stopAll() override;
  void setListener(const math::Vec3f& pos, const math::Vec3f& fwd,
                   const math::Vec3f& up) override;
  void update() override;
  void shutdown() override;

  bool saveWav(const std::string& path, std::string* err = nullptr) const;
  const std::vector<std::int16_t>& rendered() const { return rendered_; }
  std::size_t renderedFrames() const;
  bool initialized() const { return initialized_; }

 private:
  audio::Mixer mixer_;
  hal::AudioSpec spec_{};
  std::vector<std::int16_t> rendered_;
  bool initialized_ = false;
};

}  // namespace platform
}  // namespace gta67
