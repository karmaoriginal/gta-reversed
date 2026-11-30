// Backend AAudio. Ver aaudio_device.h.

#if !defined(__ANDROID__) && !defined(GTA67_HOST_AAUDIO_CHECK)
#error "aaudio_device.cpp solo compila en Android (NDK) o con GTA67_HOST_AAUDIO_CHECK"
#endif

#include "gta67/platform/android/aaudio_device.h"

#include <span>

#include "gta67/core/log.h"

namespace gta67 {
namespace platform {

AaudioDevice::AaudioDevice() = default;

AaudioDevice::~AaudioDevice() { shutdown(); }

bool AaudioDevice::init(const hal::AudioSpec& spec) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (initialized_) return true;
  if (spec.sampleRate == 0 || spec.channels == 0 || spec.channels > 2) {
    setLastError(kErrAudio + 1, "aaudio: bad spec");
    return false;
  }
  requested_ = spec;
  if (!openStreamLocked()) return false;
  initialized_ = true;
  GTA67_LOG_INFO("aaudio: init %u Hz ch=%u (pedido %u/%u)", actualRate_.load(),
                 actualChannels_.load(), spec.sampleRate, spec.channels);
  return true;
}

bool AaudioDevice::openStreamLocked() {
  AAudioStreamBuilder* builder = nullptr;
  if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK || !builder) {
    setLastError(kErrAudio + 2, "aaudio: createStreamBuilder");
    return false;
  }
  AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
  AAudioStreamBuilder_setSampleRate(builder, static_cast<int32_t>(requested_.sampleRate));
  AAudioStreamBuilder_setChannelCount(builder, requested_.channels);
  AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
  AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
  AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
  AAudioStreamBuilder_setDataCallback(builder, &AaudioDevice::dataCallback, this);
  AAudioStreamBuilder_setErrorCallback(builder, &AaudioDevice::errorCallback, this);
  AAudioStream* stream = nullptr;
  const aaudio_result_t opened = AAudioStreamBuilder_openStream(builder, &stream);
  AAudioStreamBuilder_delete(builder);
  if (opened != AAUDIO_OK || !stream) {
    setLastError(kErrAudio + 3, "aaudio: openStream");
    return false;
  }
  const int32_t rate = AAudioStream_getSampleRate(stream);
  const int32_t ch = AAudioStream_getChannelCount(stream);
  if (rate <= 0 || (ch != 1 && ch != 2)) {
    AAudioStream_close(stream);
    setLastError(kErrAudio + 4, "aaudio: bad granted format");
    return false;
  }
  // El mixer se fija al formato concedido en la primera apertura (init es
  // no-op si ya existe). Si una reapertura concediera otra tasa, el mixer
  // conserva la original y el tono se desplazaría (sin resampleo); en la
  // práctica AAudio concede la misma tasa al mismo builder.
  mixer_.init(static_cast<std::uint32_t>(rate), static_cast<std::uint16_t>(ch));
  actualRate_.store(static_cast<std::uint32_t>(rate));
  actualChannels_.store(static_cast<std::uint16_t>(ch));
  if (AAudioStream_requestStart(stream) != AAUDIO_OK) {
    AAudioStream_close(stream);
    setLastError(kErrAudio + 5, "aaudio: requestStart");
    return false;
  }
  stream_ = stream;
  return true;
}

void AaudioDevice::closeStreamLocked() {
  if (!stream_) return;
  AAudioStream_requestStop(stream_);
  AAudioStream_close(stream_);
  stream_ = nullptr;
}

aaudio_data_callback_result_t AaudioDevice::dataCallback(AAudioStream* /*stream*/, void* userData,
                                                         void* audioData, int32_t numFrames) {
  auto* self = static_cast<AaudioDevice*>(userData);
  if (!audioData || numFrames <= 0) return AAUDIO_CALLBACK_RESULT_CONTINUE;
  const std::uint16_t ch = self->actualChannels_.load();
  if (ch == 0) return AAUDIO_CALLBACK_RESULT_CONTINUE;
  std::lock_guard<std::mutex> lock(self->mutex_);
  std::span<std::int16_t> out(static_cast<std::int16_t*>(audioData),
                              static_cast<std::size_t>(numFrames) * ch);
  self->mixer_.render(out);
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

void AaudioDevice::errorCallback(AAudioStream* /*stream*/, void* userData,
                                 aaudio_result_t error) {
  auto* self = static_cast<AaudioDevice*>(userData);
  GTA67_LOG_ERROR("aaudio: stream error %d", static_cast<int>(error));
  self->errorPending_.store(true);
}

hal::VoiceId AaudioDevice::playPcm(std::span<const std::int16_t> pcm, const hal::PlayParams& p) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_ || !stream_) return hal::kInvalidVoice;
  return mixer_.play(pcm, p);
}

void AaudioDevice::setVoiceParams(hal::VoiceId v, float volume, float pitch) {
  std::lock_guard<std::mutex> lock(mutex_);
  mixer_.setParams(v, volume, pitch);
}

void AaudioDevice::stop(hal::VoiceId v) {
  std::lock_guard<std::mutex> lock(mutex_);
  mixer_.stop(v);
}

void AaudioDevice::stopAll() {
  std::lock_guard<std::mutex> lock(mutex_);
  mixer_.stopAll();
}

void AaudioDevice::setListener(const math::Vec3f& pos, const math::Vec3f& fwd,
                               const math::Vec3f& up) {
  std::lock_guard<std::mutex> lock(mutex_);
  mixer_.setListener(pos, fwd, up);
}

void AaudioDevice::update() {
  if (!errorPending_.load()) return;
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    errorPending_.store(false);
    return;
  }
  GTA67_LOG_INFO("aaudio: reopening stream after error");
  closeStreamLocked();
  if (openStreamLocked()) {
    errorPending_.store(false);
  } else {
    setLastError(kErrAudio + 6, "aaudio: reopen failed");
  }
}

void AaudioDevice::shutdown() {
  std::lock_guard<std::mutex> lock(mutex_);
  closeStreamLocked();
  mixer_.stopAll();
  errorPending_.store(false);
  initialized_ = false;
}

}  // namespace platform
}  // namespace gta67
