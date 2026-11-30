#pragma once

// Device gráfico nulo: valida y registra draw calls para tests (sin GPU).

#include <unordered_map>
#include <utility>

#include "gta67/hal/hal.h"

namespace gta67 {
namespace platform {

class NullGraphics : public hal::IGraphicsDevice {
 public:
  bool init(std::uint32_t width, std::uint32_t height) override;
  void resize(std::uint32_t width, std::uint32_t height) override;
  hal::TextureId createTexture2D(std::uint32_t w, std::uint32_t h, hal::TextureFormat fmt,
                                 std::span<const std::uint8_t> rgba) override;
  void destroyTexture(hal::TextureId t) override;
  void drawIndexed(std::span<const float> positions3, std::span<const float> uvs,
                   std::span<const std::uint8_t> colors4,
                   std::span<const std::uint32_t> indices, hal::TextureId tex,
                   const math::Mat4f& mvp) override;
  void clear(float r, float g, float b, float a) override;
  void beginFrame() override;
  void endFrame() override;
  hal::GfxStats stats() const override { return stats_; }
  void shutdown() override;

  std::uint32_t frames() const { return frames_; }

 private:
  hal::GfxStats stats_{};
  std::unordered_map<hal::TextureId, std::pair<std::uint32_t, std::uint32_t>> textures_;
  hal::TextureId next_tex_ = 1;
  std::uint32_t frames_ = 0;
  bool initialized_ = false;
};

}  // namespace platform
}  // namespace gta67
