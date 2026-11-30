#pragma once

// Backend de audio AAudio (Android, API 26+; minSdk 29).
// Un stream PCM_I16 de salida; el data-callback de AAudio mezcla con
// audio::Mixer (mismo mixer determinista que el sink WAV de host).
// Hilos: AAudio mezcla en su propio hilo; todos los métodos protegen el
// mixer con mutex. Si el stream reporta error, update() intenta reabrirlo.
// Sin stream (init fallido), play/stop/update son no-op seguros.

#if !defined(__ANDROID__) && !defined(GTA67_HOST_AAUDIO_CHECK)
#error "aaudio_device.h solo compila en Android (NDK) o con GTA67_HOST_AAUDIO_CHECK"
#endif

#include <atomic>
#include <cstdint>
#include <mutex>

#include "gta67/audio/mixer.h"
#include "gta67/hal/hal.h"

#if defined(__ANDROID__)
#include <aaudio/AAudio.h>
#else
#include "aaudio/AAudio.h"
#endif

namespace gta67 {
namespace platform {

class AaudioDevice : public hal::IAudioBackend {
 public:
  AaudioDevice();
  ~AaudioDevice() override;
  AaudioDevice(const AaudioDevice&) = delete;
  AaudioDevice& operator=(const AaudioDevice&) = delete;

  bool init(const hal::AudioSpec& spec) override;
  hal::VoiceId playPcm(std::span<const std::int16_t> pcm, const hal::PlayParams& p) override;
  void setVoiceParams(hal::VoiceId v, float volume, float pitch) override;
  void stop(hal::VoiceId v) override;
  void stopAll() override;
  void setListener(const math::Vec3f& pos, const math::Vec3f& fwd,
                   const math::Vec3f& up) override;
  void update() override;  // reabre el stream si hubo error
  void shutdown() override;

  // Tasa/canales reales concedidos (el synth de Game debe usar estos).
  std::uint32_t actualRate() const { return actualRate_.load(); }
  std::uint16_t actualChannels() const { return actualChannels_.load(); }
  bool streamOpen() const { return stream_ != nullptr; }

 private:
  static aaudio_data_callback_result_t dataCallback(AAudioStream* stream, void* userData,
                                                    void* audioData, int32_t numFrames);
  static void errorCallback(AAudioStream* stream, void* userData, aaudio_result_t error);
  bool openStreamLocked();  // con mutex_ tomado
  void closeStreamLocked();  // con mutex_ tomado

  audio::Mixer mixer_;
  hal::AudioSpec requested_{};
  std::atomic<std::uint32_t> actualRate_{0};
  std::atomic<std::uint16_t> actualChannels_{0};
  AAudioStream* stream_ = nullptr;
  std::mutex mutex_;
  std::atomic<bool> errorPending_{false};
  bool initialized_ = false;
};

}  // namespace platform
}  // namespace gta67
