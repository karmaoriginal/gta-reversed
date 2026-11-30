#pragma once

// HAL: contratos núcleo<->plataforma. El core solo ve estas interfaces;
// host_stub y android las implementan. Header-only, tipos de ancho fijo.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "gta67/math/vec.h"

namespace gta67 {
namespace hal {

// ---------- Ficheros ----------
class IStream {
 public:
  virtual ~IStream() = default;
  virtual std::size_t read(void* dst, std::size_t n) = 0;
  virtual std::size_t write(const void* src, std::size_t n) = 0;  // 0 si RO
  virtual std::size_t size() = 0;
  virtual bool seek(std::size_t pos) = 0;
  virtual std::size_t tell() = 0;
};

class IFileSystem {
 public:
  virtual ~IFileSystem() = default;
  // Recurso empaquetado de solo lectura (assets Android / carpeta host).
  virtual std::unique_ptr<IStream> openAsset(std::string_view path) = 0;
  // Fichero de usuario lectura/escritura (guardados, config).
  virtual std::unique_ptr<IStream> openUserFile(std::string_view name, bool write) = 0;
};

// ---------- Reloj ----------
class IClock {
 public:
  virtual ~IClock() = default;
  virtual std::uint64_t nowNanos() = 0;  // monotónico
};

// ---------- Audio ----------
using VoiceId = std::uint32_t;
constexpr VoiceId kInvalidVoice = 0;

struct AudioSpec {
  std::uint32_t sampleRate = 44100;
  std::uint16_t channels = 2;
};

struct PlayParams {
  float volume = 1.0f;  // lineal 0..1+
  float pitch = 1.0f;
  bool loop = false;
  bool positional = false;
  math::Vec3f position{};
  float minDist = 5.0f, maxDist = 120.0f;
};

class IAudioBackend {
 public:
  virtual ~IAudioBackend() = default;
  virtual bool init(const AudioSpec& spec) = 0;
  // PCM16 intercalado según spec. Devuelve voz o kInvalidVoice.
  virtual VoiceId playPcm(std::span<const std::int16_t> pcm, const PlayParams& p) = 0;
  virtual void stop(VoiceId v) = 0;
  virtual void stopAll() = 0;
  virtual void setListener(const math::Vec3f& pos, const math::Vec3f& fwd,
                           const math::Vec3f& up) = 0;
  virtual void update() = 0;
  virtual void shutdown() = 0;
};

// ---------- Gráficos ----------
using TextureId = std::uint32_t;
using MeshId = std::uint32_t;
using ProgramId = std::uint32_t;
constexpr TextureId kInvalidTexture = 0;

enum class TextureFormat : std::uint8_t { Rgba8, Rgb8 };

struct GfxStats {
  std::uint32_t drawCalls = 0;
  std::uint32_t triangles = 0;
};

class IGraphicsDevice {
 public:
  virtual ~IGraphicsDevice() = default;
  virtual bool init(std::uint32_t width, std::uint32_t height) = 0;
  virtual void resize(std::uint32_t width, std::uint32_t height) = 0;
  virtual TextureId createTexture2D(std::uint32_t w, std::uint32_t h, TextureFormat fmt,
                                    std::span<const std::uint8_t> rgba) = 0;
  virtual void destroyTexture(TextureId t) = 0;
  // Dibujo indexado mínimo (posiciones xyz + uv + color rgba8 por vértice).
  virtual void drawIndexed(std::span<const float> positions3, std::span<const float> uvs,
                           std::span<const std::uint8_t> colors4,
                           std::span<const std::uint32_t> indices, TextureId tex,
                           const math::Mat4f& mvp) = 0;
  virtual void clear(float r, float g, float b, float a) = 0;
  virtual void beginFrame() = 0;
  virtual void endFrame() = 0;  // present en device real
  virtual GfxStats stats() const = 0;
  virtual void shutdown() = 0;
};

// ---------- Entrada ----------
struct PadState {
  float leftX = 0.0f, leftY = 0.0f;    // stick izq -1..1
  float rightX = 0.0f, rightY = 0.0f;  // stick der / cámara
  bool action = false, jump = false, sprint = false, fire = false;
  bool enterExit = false, handbrake = false, lookBack = false;
  bool dpadUp = false, dpadDown = false, dpadLeft = false, dpadRight = false;
};

struct SystemKeys {
  bool back = false, start = false;
};

class IInput {
 public:
  virtual ~IInput() = default;
  virtual void poll(PadState& pad1, PadState& pad2, SystemKeys& sys) = 0;
};

// ---------- Vídeo ----------
class IVideo {
 public:
  virtual ~IVideo() = default;
  virtual bool play(std::string_view asset) = 0;
  virtual void stop() = 0;
  virtual bool playing() const = 0;
  virtual void update() = 0;
};

// ---------- Log de plataforma ----------
class IPlatformLog {
 public:
  virtual ~IPlatformLog() = default;
  virtual void write(int level /*0..5*/, std::string_view msg) = 0;
};

}  // namespace hal
}  // namespace gta67
