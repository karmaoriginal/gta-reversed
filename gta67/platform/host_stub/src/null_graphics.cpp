#include "gta67/platform/host/null_graphics.h"

#include "gta67/core/log.h"

namespace gta67 {
namespace platform {

bool NullGraphics::init(std::uint32_t width, std::uint32_t height) {
  (void)width;
  (void)height;
  initialized_ = true;
  return true;
}

void NullGraphics::resize(std::uint32_t width, std::uint32_t height) {
  (void)width;
  (void)height;
}

hal::TextureId NullGraphics::createTexture2D(std::uint32_t w, std::uint32_t h,
                                             hal::TextureFormat fmt,
                                             std::span<const std::uint8_t> rgba) {
  if (!initialized_ || w == 0 || h == 0) return hal::kInvalidTexture;
  const std::size_t bpp = fmt == hal::TextureFormat::Rgba8 ? 4 : 3;
  if (rgba.size() != static_cast<std::size_t>(w) * h * bpp) return hal::kInvalidTexture;
  const hal::TextureId id = next_tex_++;
  textures_[id] = {w, h};
  return id;
}

void NullGraphics::destroyTexture(hal::TextureId t) { textures_.erase(t); }

void NullGraphics::drawIndexed(std::span<const float> positions3,
                               std::span<const float> normals3, std::span<const float> uvs,
                               std::span<const std::uint8_t> colors4,
                               std::span<const std::uint32_t> indices, hal::TextureId tex,
                               const math::Mat4f& mvp, const hal::MaterialState& material,
                               hal::DrawMode mode) {
  (void)mvp;
  if (!initialized_) {
    setLastError(kErrGraphics + 1, "draw before init");
    return;
  }
  const bool normalsOk =
      normals3.empty() ? mode == hal::DrawMode::Unlit
                       : (normals3.size() % 3 == 0 && normals3.size() == positions3.size());
  if (positions3.size() % 3 != 0 || uvs.size() % 2 != 0 || colors4.size() % 4 != 0 ||
      indices.size() % 3 != 0 || positions3.size() / 3 != uvs.size() / 2 ||
      positions3.size() / 3 != colors4.size() / 4 || !normalsOk) {
    setLastError(kErrGraphics + 2, "drawIndexed: inconsistent vertex spans");
    return;
  }
  lastMode_ = mode;
  lastMaterial_ = material;
  if (tex != 0 && !textures_.count(tex)) {
    setLastError(kErrGraphics + 3, "drawIndexed: unknown texture");
    return;
  }
  for (auto i : indices) {
    if (i >= positions3.size() / 3) {
      setLastError(kErrGraphics + 4, "drawIndexed: index out of range");
      return;
    }
  }
  stats_.drawCalls++;
  stats_.triangles += static_cast<std::uint32_t>(indices.size() / 3);
}

void NullGraphics::clear(float r, float g, float b, float a) {
  (void)r;
  (void)g;
  (void)b;
  (void)a;
}

void NullGraphics::beginFrame() {
  stats_ = hal::GfxStats{};
}

void NullGraphics::endFrame() { ++frames_; }

void NullGraphics::shutdown() {
  textures_.clear();
  initialized_ = false;
}

}  // namespace platform
}  // namespace gta67
