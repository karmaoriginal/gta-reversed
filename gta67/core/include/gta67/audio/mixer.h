#pragma once

// Mezclador software determinista (sin dependencias de plataforma).
// - PCM16 intercalado, 1-2 canales, sampleRate arbitraria (sin resampleo de
//   tasa: el PCM se asume a la tasa del mixer; `pitch` sí re-muestrea).
// - `render()` es puro avance de cursores: misma secuencia de llamadas,
//   misma salida, bit a bit.
// Los backends (fichero WAV en host, AAudio en Android) consumen `render()`.

#include <cmath>
#include <cstdint>
#include <span>
#include <vector>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace audio {

class Mixer {
 public:
  bool init(std::uint32_t sampleRate, std::uint16_t channels) {
    if (initialized_) return true;
    if (sampleRate == 0 || channels == 0 || channels > 2) return false;
    sampleRate_ = sampleRate;
    channels_ = channels;
    initialized_ = true;
    return true;
  }

  hal::VoiceId play(std::span<const std::int16_t> pcm, const hal::PlayParams& p) {
    if (!initialized_ || pcm.empty() || pcm.size() % channels_ != 0) return hal::kInvalidVoice;
    if (!(p.pitch > 0.0f)) return hal::kInvalidVoice;
    Voice v;
    v.samples.assign(pcm.begin(), pcm.end());
    v.frames = v.samples.size() / channels_;
    v.params = p;
    v.id = nextVoice_++;
    voices_.push_back(std::move(v));
    return v.id;
  }

  void setParams(hal::VoiceId id, float volume, float pitch) {
    if (!(pitch > 0.0f)) return;
    for (auto& v : voices_) {
      if (v.id == id) {
        v.params.volume = volume;
        v.params.pitch = pitch;
        return;
      }
    }
  }

  void stop(hal::VoiceId id) {
    for (auto it = voices_.begin(); it != voices_.end(); ++it) {
      if (it->id == id) {
        voices_.erase(it);
        return;
      }
    }
  }

  void stopAll() { voices_.clear(); }

  void setListener(const math::Vec3f& pos, const math::Vec3f& fwd, const math::Vec3f& up) {
    listenerPos_ = pos;
    listenerFwd_ = fwd;
    listenerUp_ = up;
  }

  // Mezcla `out.size()/channels_` frames y avanza. Voces one-shot que
  // terminan se eliminan al final del render.
  void render(std::span<std::int16_t> out) {
    const std::size_t frames = channels_ == 0 ? 0 : out.size() / channels_;
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = 0;
    if (!initialized_ || frames == 0) return;
    std::vector<float> acc(out.size(), 0.0f);
    for (auto& v : voices_) {
      float gainL = v.params.volume, gainR = v.params.volume;
      applyPositional(v, gainL, gainR);
      for (std::size_t f = 0; f < frames; ++f) {
        float pos = v.cursor;
        std::size_t i0 = static_cast<std::size_t>(pos);
        float frac = pos - static_cast<float>(i0);
        if (v.params.loop) {
          i0 %= v.frames;
        } else if (i0 >= v.frames) {
          v.cursor = static_cast<float>(v.frames);  // marcada para borrar
          break;
        }
        std::size_t i1 = i0 + 1;
        if (v.params.loop) {
          i1 %= v.frames;
        } else if (i1 >= v.frames) {
          i1 = i0;
          frac = 0.0f;
        }
        for (std::uint16_t c = 0; c < channels_; ++c) {
          const float s0 = static_cast<float>(v.samples[i0 * channels_ + c]);
          const float s1 = static_cast<float>(v.samples[i1 * channels_ + c]);
          const float g = (channels_ == 2 && c == 1) ? gainR : gainL;
          acc[f * channels_ + c] += (s0 + (s1 - s0) * frac) * g;
        }
        v.cursor += v.params.pitch;
      }
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
      const float s = acc[i];
      out[i] = s >= 32767.0f ? 32767 : (s <= -32768.0f ? -32768 : static_cast<std::int16_t>(s));
    }
    // Purga one-shots terminadas.
    for (auto it = voices_.begin(); it != voices_.end();) {
      if (!it->params.loop && it->cursor >= static_cast<float>(it->frames))
        it = voices_.erase(it);
      else
        ++it;
    }
  }

  std::size_t voiceCount() const { return voices_.size(); }
  bool initialized() const { return initialized_; }

 private:
  struct Voice {
    hal::VoiceId id = hal::kInvalidVoice;
    std::vector<std::int16_t> samples;
    std::size_t frames = 0;
    float cursor = 0.0f;  // en frames (pitch != 1 => fraccional)
    hal::PlayParams params;
  };

  void applyPositional(const Voice& v, float& gainL, float& gainR) const {
    if (!v.params.positional) return;
    const math::Vec3f d{v.params.position.x - listenerPos_.x,
                        v.params.position.y - listenerPos_.y,
                        v.params.position.z - listenerPos_.z};
    const float dist = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    const float span = v.params.maxDist - v.params.minDist;
    float att = span > 0.0f ? 1.0f - (dist - v.params.minDist) / span : 1.0f;
    if (att < 0.0f) att = 0.0f;
    if (att > 1.0f) att = 1.0f;
    float pan = 0.5f;  // 0=L 1=R
    if (channels_ == 2 && dist > 1e-6f) {
      // right = normalize(cross(fwd, up))
      const math::Vec3f f = listenerFwd_, u = listenerUp_;
      math::Vec3f r{f.y * u.z - f.z * u.y, f.z * u.x - f.x * u.z, f.x * u.y - f.y * u.x};
      const float rl = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z);
      if (rl > 1e-6f) {
        r.x /= rl;
        r.y /= rl;
        r.z /= rl;
        float side = (d.x * r.x + d.y * r.y + d.z * r.z) / dist;
        if (side < -1.0f) side = -1.0f;
        if (side > 1.0f) side = 1.0f;
        pan = 0.5f + 0.5f * side;
      }
    }
    constexpr float kHalfPi = 1.57079632679f;
    gainL *= att * std::cos(pan * kHalfPi);
    gainR *= att * std::sin(pan * kHalfPi);
  }

  std::uint32_t sampleRate_ = 0;
  std::uint16_t channels_ = 0;
  std::vector<Voice> voices_;
  hal::VoiceId nextVoice_ = 1;
  math::Vec3f listenerPos_{0, 0, 0}, listenerFwd_{0, 0, -1}, listenerUp_{0, 1, 0};
  bool initialized_ = false;
};

}  // namespace audio
}  // namespace gta67
