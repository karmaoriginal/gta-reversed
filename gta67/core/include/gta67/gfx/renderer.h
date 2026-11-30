#pragma once

// Renderer: API de alto nivel sobre hal::IGraphicsDevice. Portable y testeable
// (funciona con NullGraphics o un mock). Responsabilidades:
// - Frame: begin/end, clear; la resolución la gestiona el device.
// - Parámetros de frame (FrameParams): cámara, sol, ambiente, niebla, cielo.
// - Dibujo de mallas (opacas/transparentes), cielo, partículas y quads UI.
// - Estadísticas propias + las del device (para F10).
// Nota: IGraphicsDevice es un pipeline simple (MVP + textura + color vértice);
// el backend GLES3 usa los shaders PBR de shaders.h internamente para las
// mallas; aquí se emiten drawIndexed con el color/albedo por vértice.

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "gta67/gfx/camera.h"
#include "gta67/gfx/lights.h"
#include "gta67/gfx/material.h"
#include "gta67/gfx/particles.h"
#include "gta67/hal/hal.h"
#include "gta67/math/vec.h"
#include "gta67/res/resources.h"

namespace gta67 {
namespace gfx {

struct FrameParams {
  Camera camera;
  DirLight sun;
  math::Vec3f ambient{0.2f, 0.2f, 0.25f};
  Fog fog;
  math::Vec3f skyTop{0.3f, 0.5f, 0.9f};
  math::Vec3f skyBottom{0.7f, 0.8f, 0.9f};
  std::vector<PointLight> pointLights;  // se recortan a kMaxPointLights
  math::Vec4f clearColor{0.1f, 0.15f, 0.25f, 1.0f};
};

struct DrawStats {
  std::uint32_t draws = 0;
  std::uint32_t triangles = 0;
  std::uint32_t culled = 0;
  std::uint32_t skipped = 0;  // descartados por presupuesto (F10)
  void reset() { *this = DrawStats{}; }
};

class Renderer {
 public:
  explicit Renderer(hal::IGraphicsDevice* gfx);
  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;

  bool init(std::uint32_t width, std::uint32_t height, std::string* err = nullptr);
  void shutdown();
  void resize(std::uint32_t width, std::uint32_t height);

  void beginFrame(const FrameParams& params);
  void endFrame();

  // Malla con material y transformada; culling por esfera si radius>0.
  bool drawMesh(const res::MeshData& mesh, const Material& mat, const math::Mat4f& model,
                float boundRadius = 0.0f);
  bool drawSky();
  bool drawParticles(const ParticlePool& pool);
  // Quad 2D en píxeles (origen arriba-izquierda), color RGBA8.
  bool drawQuad2D(float x, float y, float w, float h, std::uint32_t rgba);
  // Texturas 2D (el HUD sube su capa de texto aquí).
  hal::TextureId createTexture(std::uint32_t w, std::uint32_t h,
                               std::span<const std::uint8_t> rgba);
  void destroyTexture(hal::TextureId t);
  bool drawTexturedQuad2D(hal::TextureId tex, float x, float y, float w, float h);

  const DrawStats& stats() const { return stats_; }
  const hal::GfxStats& deviceStats() const { return deviceStats_; }
  // Presupuesto de draws 3D por frame (0 = ilimitado). El HUD 2D está exento.
  void setMaxDraws(std::uint32_t n) { maxDraws_ = n; }
  std::uint32_t maxDraws() const { return maxDraws_; }
  bool ready() const { return ready_; }

 private:
  hal::IGraphicsDevice* gfx_ = nullptr;
  Camera camera_;
  math::Vec3f skyTop_{0.3f, 0.5f, 0.9f};
  math::Vec3f skyBottom_{0.7f, 0.8f, 0.9f};
  math::Mat4f viewProj_;
  std::uint32_t fbW_ = 0, fbH_ = 0;
  std::uint32_t maxDraws_ = 0;
  bool overBudget();  // cuenta skipped si se excede
  DrawStats stats_;
  hal::GfxStats deviceStats_{};
  std::vector<std::uint8_t> colorScratch_;
  std::vector<float> vertScratch_;
  std::vector<float> uvScratch_;
  std::vector<std::uint32_t> idxScratch_;
  bool ready_ = false;
  bool inFrame_ = false;
};

}  // namespace gfx
}  // namespace gta67
