#pragma once

// Síntesis PCM determinista (header-only): primitivas + efectos del juego.
// Todo mono duplicado a `channels` (1-2); sin ruido no periódico en loops.

#include <cmath>
#include <cstdint>
#include <vector>

namespace gta67 {
namespace audio {

inline void sineMono(std::vector<std::int16_t>& out, float freqHz, std::uint32_t sampleRate,
                     std::size_t frames, float amp01) {
  out.resize(frames);
  const float step = 2.0f * 3.14159265359f * freqHz / static_cast<float>(sampleRate);
  for (std::size_t n = 0; n < frames; ++n)
    out[n] = static_cast<std::int16_t>(std::sin(step * static_cast<float>(n)) * amp01 * 32767.0f);
}

inline void squareMono(std::vector<std::int16_t>& out, float freqHz, std::uint32_t sampleRate,
                       std::size_t frames, float amp01) {
  out.resize(frames);
  const float step = 2.0f * 3.14159265359f * freqHz / static_cast<float>(sampleRate);
  const auto hi = static_cast<std::int16_t>(amp01 * 32767.0f);
  for (std::size_t n = 0; n < frames; ++n)
    out[n] = std::sin(step * static_cast<float>(n)) >= 0.0f ? hi : static_cast<std::int16_t>(-hi);
}

// Ruido blanco LCG (seed fijo => determinista). Solo para one-shots.
inline void noiseMono(std::vector<std::int16_t>& out, std::size_t frames, float amp01,
                      std::uint32_t seed = 12345) {
  out.resize(frames);
  std::uint32_t s = seed;
  for (std::size_t n = 0; n < frames; ++n) {
    s = s * 1664525u + 1013904223u;
    const float u = static_cast<float>(s >> 8) / 8388608.0f - 1.0f;  // [-1, 1)
    out[n] = static_cast<std::int16_t>(u * amp01 * 32767.0f);
  }
}

inline void mixInto(std::vector<std::int16_t>& dst, const std::vector<std::int16_t>& src,
                    float gain = 1.0f) {
  if (dst.size() < src.size()) dst.resize(src.size(), 0);
  for (std::size_t i = 0; i < src.size(); ++i) {
    const float s = static_cast<float>(dst[i]) + static_cast<float>(src[i]) * gain;
    dst[i] = s >= 32767.0f ? 32767 : (s <= -32768.0f ? -32768 : static_cast<std::int16_t>(s));
  }
}

inline void fadeMono(std::vector<std::int16_t>& buf, std::size_t fadeFrames) {
  if (buf.empty() || fadeFrames == 0) return;
  if (fadeFrames * 2 > buf.size()) fadeFrames = buf.size() / 2;
  for (std::size_t i = 0; i < fadeFrames; ++i) {
    const float g = static_cast<float>(i) / static_cast<float>(fadeFrames);
    buf[i] = static_cast<std::int16_t>(static_cast<float>(buf[i]) * g);
    const std::size_t j = buf.size() - 1 - i;
    buf[j] = static_cast<std::int16_t>(static_cast<float>(buf[j]) * g);
  }
}

inline std::vector<std::int16_t> toInterleaved(const std::vector<std::int16_t>& mono,
                                               std::uint16_t channels) {
  std::vector<std::int16_t> out;
  out.reserve(mono.size() * channels);
  for (auto s : mono)
    for (std::uint16_t c = 0; c < channels; ++c) out.push_back(s);
  return out;
}

// Campana de misión superada: 660 Hz (0-0.2 s) + 880 Hz (0.15-0.45 s).
inline std::vector<std::int16_t> makeChime(std::uint32_t sampleRate, std::uint16_t channels) {
  const std::size_t n1 = static_cast<std::size_t>(0.20f * sampleRate);
  const std::size_t n2 = static_cast<std::size_t>(0.30f * sampleRate);
  const std::size_t off = static_cast<std::size_t>(0.15f * sampleRate);
  std::vector<std::int16_t> a, b;
  sineMono(a, 660.0f, sampleRate, n1, 0.5f);
  sineMono(b, 880.0f, sampleRate, n2, 0.5f);
  fadeMono(a, sampleRate / 100);
  fadeMono(b, sampleRate / 100);
  std::vector<std::int16_t> mono(off + n2, 0);
  mixInto(mono, a);
  for (std::size_t i = 0; i < b.size(); ++i) {
    const float s = static_cast<float>(mono[off + i]) + static_cast<float>(b[i]);
    mono[off + i] = s >= 32767.0f ? 32767 : static_cast<std::int16_t>(s);
  }
  return toInterleaved(mono, channels);
}

// Blip de aviso (wanted): cuadrada 220 Hz, 0.12 s.
inline std::vector<std::int16_t> makeBlip(std::uint32_t sampleRate, std::uint16_t channels) {
  std::vector<std::int16_t> mono;
  squareMono(mono, 220.0f, sampleRate, static_cast<std::size_t>(0.12f * sampleRate), 0.35f);
  fadeMono(mono, sampleRate / 200);
  return toInterleaved(mono, channels);
}

// Loop de motor 0.25 s: armónicos con ciclos enteros => empalme perfecto.
inline std::vector<std::int16_t> makeEngineLoop(std::uint32_t sampleRate, std::uint16_t channels) {
  const std::size_t n = sampleRate / 4;
  std::vector<std::int16_t> mono(n, 0);
  const struct Harm {
    int cycles;
    float amp;
  } harms[] = {{12, 0.45f}, {24, 0.22f}, {36, 0.12f}, {49, 0.06f}};
  for (std::size_t i = 0; i < n; ++i) {
    float s = 0.0f;
    for (const auto& h : harms)
      s += std::sin(2.0f * 3.14159265359f * h.cycles * static_cast<float>(i) /
                    static_cast<float>(n)) *
           h.amp;
    mono[i] = static_cast<std::int16_t>(s * 32767.0f);
  }
  return toInterleaved(mono, channels);
}

}  // namespace audio
}  // namespace gta67
