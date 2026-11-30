#pragma once

// Lectores de formatos compatibles (header-only, little-endian):
// - TGA sin comprimir truecolor (tipo 2), 24/32 bpp -> RGBA8.
// - WAV PCM 8/16 bits mono/estéreo -> PCM16 intercalado.
// - G67M v1 (malla propia GTA67): pos/normal/uv + índices.
// - G67PAK v1 (paquete propio): tabla hash->(offset,size) + blobs.
// Todos validan tamaños y rangos; `err` opcional recibe el motivo.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "gta67/hal/hal.h"
#include "gta67/util/keygen.h"

namespace gta67 {
namespace res {

struct ImageRGBA {
  std::uint32_t w = 0, h = 0;
  std::vector<std::uint8_t> px;  // RGBA8, fila 0 = ARRIBA
};

inline bool decodeTGA(std::span<const std::uint8_t> file, ImageRGBA& out,
                      std::string* err = nullptr) {
  auto fail = [&](const char* m) {
    if (err) *err = m;
    return false;
  };
  if (file.size() < 18) return fail("tga: short header");
  const std::uint8_t idLen = file[0];
  const std::uint8_t colorMap = file[1];
  const std::uint8_t type = file[2];
  if (colorMap != 0) return fail("tga: colormap unsupported");
  if (type != 2) return fail("tga: only type 2 (uncompressed truecolor)");
  const std::uint16_t w = static_cast<std::uint16_t>(file[12] | (file[13] << 8));
  const std::uint16_t h = static_cast<std::uint16_t>(file[14] | (file[15] << 8));
  const std::uint8_t bpp = file[16];
  const std::uint8_t desc = file[17];
  if (w == 0 || h == 0) return fail("tga: zero dims");
  if (bpp != 24 && bpp != 32) return fail("tga: only 24/32 bpp");
  if (w > 8192 || h > 8192) return fail("tga: dims too large");
  const bool topLeft = (desc & 0x20) != 0;
  const std::size_t pixelBytes = bpp / 8;
  const std::size_t need = 18u + idLen + static_cast<std::size_t>(w) * h * pixelBytes;
  if (file.size() < need) return fail("tga: truncated pixels");
  out.w = w;
  out.h = h;
  out.px.resize(static_cast<std::size_t>(w) * h * 4);
  const std::uint8_t* src = file.data() + 18 + idLen;
  for (std::uint32_t y = 0; y < h; ++y) {
    const std::uint32_t srcY = topLeft ? y : (h - 1 - y);
    for (std::uint32_t x = 0; x < w; ++x) {
      const std::uint8_t* p = src + (static_cast<std::size_t>(srcY) * w + x) * pixelBytes;
      std::uint8_t* d = out.px.data() + (static_cast<std::size_t>(y) * w + x) * 4;
      d[0] = p[2];
      d[1] = p[1];
      d[2] = p[0];
      d[3] = pixelBytes == 4 ? p[3] : 255;
    }
  }
  return true;
}

struct PcmAudio {
  std::uint32_t sampleRate = 0;
  std::uint16_t channels = 0;
  std::vector<std::int16_t> samples;  // intercalado
};

inline bool decodeWAV(std::span<const std::uint8_t> file, PcmAudio& out,
                      std::string* err = nullptr) {
  auto fail = [&](const char* m) {
    if (err) *err = m;
    return false;
  };
  if (file.size() < 44) return fail("wav: too short");
  if (std::memcmp(file.data(), "RIFF", 4) != 0 || std::memcmp(file.data() + 8, "WAVE", 4) != 0)
    return fail("wav: not RIFF/WAVE");
  auto u16 = [&](std::size_t o) -> std::uint16_t {
    return static_cast<std::uint16_t>(file[o] | (file[o + 1] << 8));
  };
  auto u32 = [&](std::size_t o) -> std::uint32_t {
    return static_cast<std::uint32_t>(file[o] | (file[o + 1] << 8) | (file[o + 2] << 16) |
                                      (file[o + 3] << 24));
  };
  std::uint16_t audioFmt = 0, channels = 0, bits = 0;
  std::uint32_t rate = 0;
  std::size_t dataOff = 0, dataLen = 0;
  bool haveFmt = false;
  std::size_t o = 12;
  while (o + 8 <= file.size()) {
    const std::uint32_t chunkLen = u32(o + 4);
    if (o + 8 + chunkLen > file.size()) break;
    if (std::memcmp(file.data() + o, "fmt ", 4) == 0) {
      if (chunkLen < 16) return fail("wav: bad fmt");
      audioFmt = u16(o + 8);
      channels = u16(o + 10);
      rate = u32(o + 12);
      bits = u16(o + 22);
      haveFmt = true;
    } else if (std::memcmp(file.data() + o, "data", 4) == 0) {
      dataOff = o + 8;
      dataLen = chunkLen;
    }
    o += 8 + chunkLen + (chunkLen & 1);  // chunks alineados a par
  }
  if (!haveFmt) return fail("wav: no fmt chunk");
  if (dataLen == 0) return fail("wav: no data");
  if (audioFmt != 1) return fail("wav: only PCM");
  if (channels == 0 || channels > 2) return fail("wav: only mono/stereo");
  if (bits != 8 && bits != 16) return fail("wav: only 8/16 bit");
  if (rate == 0 || rate > 192000) return fail("wav: bad rate");
  out.sampleRate = rate;
  out.channels = channels;
  if (bits == 16) {
    const std::size_t n = dataLen / 2;
    out.samples.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
      const std::size_t p = dataOff + i * 2;
      out.samples[i] = static_cast<std::int16_t>(file[p] | (file[p + 1] << 8));
    }
  } else {
    out.samples.resize(dataLen);
    for (std::size_t i = 0; i < dataLen; ++i)
      out.samples[i] = static_cast<std::int16_t>((static_cast<int>(file[dataOff + i]) - 128) * 256);
  }
  return true;
}

// Codifica PCM16 intercalado a WAV/RIFF (mono/estéreo). Inverso exacto de
// decodeWAV para 16 bits; se usa para el sink de fichero en host y tests.
inline bool encodeWAV(std::span<const std::int16_t> pcm, std::uint32_t sampleRate,
                      std::uint16_t channels, std::vector<std::uint8_t>& out,
                      std::string* err = nullptr) {
  auto fail = [&](const char* m) {
    if (err) *err = m;
    return false;
  };
  if (channels == 0 || channels > 2) return fail("wav: only mono/stereo");
  if (sampleRate == 0 || sampleRate > 192000) return fail("wav: bad rate");
  if (pcm.size() % channels != 0) return fail("wav: pcm/channels mismatch");
  const std::uint32_t dataLen = static_cast<std::uint32_t>(pcm.size() * 2);
  const std::uint32_t byteRate = sampleRate * channels * 2;
  out.clear();
  out.reserve(44 + dataLen);
  auto u32 = [&](std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFF));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFF));
  };
  auto u16 = [&](std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFF));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
  };
  auto tag = [&](const char* t) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(t[i]));
  };
  tag("RIFF");
  u32(36 + dataLen);
  tag("WAVE");
  tag("fmt ");
  u32(16);
  u16(1);
  u16(channels);
  u32(sampleRate);
  u32(byteRate);
  u16(static_cast<std::uint16_t>(channels * 2));
  u16(16);
  tag("data");
  u32(dataLen);
  for (auto s : pcm) u16(static_cast<std::uint16_t>(s));
  return true;
}

struct MeshData {
  std::vector<float> positions;  // xyz
  std::vector<float> normals;    // xyz
  std::vector<float> uvs;        // xy
  std::vector<std::uint32_t> indices;
};

// G67M v1 LE: "G67M", u32 ver=1, u32 vcount, u32 icount,
// vcount * (pos xyz f32, nrm xyz f32, uv xy f32), icount * u32.
inline bool decodeG67M(std::span<const std::uint8_t> file, MeshData& out,
                       std::string* err = nullptr) {
  auto fail = [&](const char* m) {
    if (err) *err = m;
    return false;
  };
  if (file.size() < 16) return fail("g67m: short header");
  if (std::memcmp(file.data(), "G67M", 4) != 0) return fail("g67m: bad magic");
  auto u32 = [&](std::size_t o) -> std::uint32_t {
    return static_cast<std::uint32_t>(file[o] | (file[o + 1] << 8) | (file[o + 2] << 16) |
                                      (static_cast<std::uint32_t>(file[o + 3]) << 24));
  };
  if (u32(4) != 1) return fail("g67m: bad version");
  const std::uint32_t vc = u32(8), ic = u32(12);
  if (vc == 0 || vc > 1000000 || ic > 10000000) return fail("g67m: bad counts");
  const std::size_t need = 16u + static_cast<std::size_t>(vc) * 32u + static_cast<std::size_t>(ic) * 4u;
  if (file.size() < need) return fail("g67m: truncated");
  out.positions.resize(static_cast<std::size_t>(vc) * 3);
  out.normals.resize(static_cast<std::size_t>(vc) * 3);
  out.uvs.resize(static_cast<std::size_t>(vc) * 2);
  // Layout por vértice [pos(12) nrm(12) uv(8)]: reordena a SoA.
  std::vector<float> interleaved(static_cast<std::size_t>(vc) * 8);
  std::memcpy(interleaved.data(), file.data() + 16, static_cast<std::size_t>(vc) * 32);
  for (std::uint32_t v = 0; v < vc; ++v) {
    out.positions[v * 3 + 0] = interleaved[v * 8 + 0];
    out.positions[v * 3 + 1] = interleaved[v * 8 + 1];
    out.positions[v * 3 + 2] = interleaved[v * 8 + 2];
    out.normals[v * 3 + 0] = interleaved[v * 8 + 3];
    out.normals[v * 3 + 1] = interleaved[v * 8 + 4];
    out.normals[v * 3 + 2] = interleaved[v * 8 + 5];
    out.uvs[v * 2 + 0] = interleaved[v * 8 + 6];
    out.uvs[v * 2 + 1] = interleaved[v * 8 + 7];
  }
  out.indices.resize(ic);
  std::memcpy(out.indices.data(), file.data() + 16 + static_cast<std::size_t>(vc) * 32,
              static_cast<std::size_t>(ic) * 4);
  for (auto i : out.indices)
    if (i >= vc) return fail("g67m: index out of range");
  return true;
}

// G67PAK v1 LE: magic[8]="G67PAK1\0", u32 ver=1, u32 count,
// count * (u32 nameHash=KeyGen::getKey(nombre), u32 offset, u32 size), blobs.
class PakReader {
 public:
  PakReader() = default;
  bool open(hal::IStream* stream, std::string* err = nullptr) {
    entries_.clear();
    if (!stream) {
      if (err) *err = "pak: null stream";
      return false;
    }
    std::uint8_t head[16];
    stream->seek(0);
    if (stream->read(head, 16) != 16) {
      if (err) *err = "pak: short header";
      return false;
    }
    if (std::memcmp(head, "G67PAK1", 7) != 0) {
      if (err) *err = "pak: bad magic";
      return false;
    }
    auto rd32 = [&](const std::uint8_t* p) -> std::uint32_t {
      return static_cast<std::uint32_t>(p[0] | (p[1] << 8) | (p[2] << 16) |
                                        (static_cast<std::uint32_t>(p[3]) << 24));
    };
    if (rd32(head + 8) != 1) {
      if (err) *err = "pak: bad version";
      return false;
    }
    const std::uint32_t count = rd32(head + 12);
    if (count > 100000) {
      if (err) *err = "pak: bad count";
      return false;
    }
    const std::size_t fileSize = stream->size();
    for (std::uint32_t i = 0; i < count; ++i) {
      std::uint8_t e[12];
      if (stream->read(e, 12) != 12) {
        if (err) *err = "pak: truncated table";
        return false;
      }
      Entry en{rd32(e), rd32(e + 4), rd32(e + 8)};
      if (static_cast<std::size_t>(en.offset) + en.size > fileSize) {
        if (err) *err = "pak: entry out of range";
        return false;
      }
      entries_.push_back(en);
    }
    stream_ = stream;
    return true;
  }

  int find(std::string_view name) const {
    const std::uint32_t h = util::KeyGen::getKey(std::string(name).c_str());
    for (std::size_t i = 0; i < entries_.size(); ++i)
      if (entries_[i].hash == h) return static_cast<int>(i);
    return -1;
  }
  std::size_t count() const { return entries_.size(); }

  bool readFile(int index, std::vector<std::uint8_t>& out, std::string* err = nullptr) const {
    if (!stream_ || index < 0 || static_cast<std::size_t>(index) >= entries_.size()) {
      if (err) *err = "pak: bad index";
      return false;
    }
    const Entry& e = entries_[static_cast<std::size_t>(index)];
    out.resize(e.size);
    if (e.size == 0) return true;
    if (!stream_->seek(e.offset) || stream_->read(out.data(), e.size) != e.size) {
      if (err) *err = "pak: read failed";
      return false;
    }
    return true;
  }

 private:
  struct Entry {
    std::uint32_t hash, offset, size;
  };
  hal::IStream* stream_ = nullptr;  // no posee
  std::vector<Entry> entries_;
};

}  // namespace res
}  // namespace gta67
