#include "gta67/gfx/renderer.h"

#include "gta67/core/log.h"
#include "gta67/gfx/shaders.h"

namespace gta67 {
namespace gfx {

Renderer::Renderer(hal::IGraphicsDevice* gfx) : gfx_(gfx) {}

bool Renderer::init(std::uint32_t width, std::uint32_t height, std::string* err) {
  if (!gfx_) {
    if (err) *err = "null IGraphicsDevice";
    return false;
  }
  // Valida que las fuentes de shader estén bien formadas (versión + main).
  const std::string sources[] = {meshVertSource(), pbrFragSource(),   skyVertSource(),
                                 skyFragSource(),  particleVertSource(), particleFragSource(),
                                 unlitVertSource(), unlitFragSource()};
  for (const auto& s : sources) {
    if (s.find("#version 300 es") == std::string::npos || s.find("void main") == std::string::npos) {
      if (err) *err = "bad embedded shader";
      return false;
    }
  }
  if (width == 0 || height == 0) {
    if (err) *err = "bad framebuffer size";
    return false;
  }
  if (!gfx_->init(width, height)) {
    if (err) *err = "device init failed";
    return false;
  }
  fbW_ = width;
  fbH_ = height;
  ready_ = true;
  return true;
}

void Renderer::shutdown() {
  if (gfx_ && ready_) gfx_->shutdown();
  ready_ = false;
  inFrame_ = false;
}

void Renderer::resize(std::uint32_t width, std::uint32_t height) {
  if (!ready_ || width == 0 || height == 0) return;
  fbW_ = width;
  fbH_ = height;
  gfx_->resize(width, height);
}

void Renderer::beginFrame(const FrameParams& params) {
  stats_.reset();
  if (!ready_ || !gfx_) return;
  camera_ = params.camera;
  skyTop_ = params.skyTop;
  skyBottom_ = params.skyBottom;
  viewProj_ = camera_.viewProj();
  hal::FrameState fs;
  fs.viewProj = viewProj_;
  fs.view = camera_.view();
  fs.cameraPos = camera_.position();
  fs.sunDir = params.sun.direction;
  fs.sunColor = params.sun.color * params.sun.intensity;
  fs.ambient = params.ambient;
  fs.fogColor = params.fog.color;
  fs.fogStart = params.fog.start;
  fs.fogEnd = params.fog.end;
  fs.fogDensity = params.fog.density;
  fs.fogMode = static_cast<std::uint8_t>(params.fog.mode);
  fs.skyTop = params.skyTop;
  fs.skyBottom = params.skyBottom;
  fs.pointCount = 0;
  for (const auto& pl : params.pointLights) {
    if (fs.pointCount >= 4) break;
    hal::FramePointLight& d = fs.points[fs.pointCount++];
    d.pos = pl.position;
    d.color = pl.color * pl.intensity;
    d.range = pl.range;
  }
  gfx_->setFrameState(fs);
  gfx_->beginFrame();
  const auto& c = params.clearColor;
  gfx_->clear(c.x, c.y, c.z, c.w);
  inFrame_ = true;
}

void Renderer::endFrame() {
  if (!ready_ || !gfx_ || !inFrame_) return;
  gfx_->endFrame();
  deviceStats_ = gfx_->stats();
  inFrame_ = false;
}

bool Renderer::overBudget() {
  if (maxDraws_ > 0 && stats_.draws >= maxDraws_) {
    ++stats_.skipped;
    return true;
  }
  return false;
}

bool Renderer::drawMesh(const res::MeshData& mesh, const Material& mat,
                        const math::Mat4f& model, float boundRadius) {
  if (!inFrame_) return false;
  if (mesh.indices.empty() || mesh.positions.empty()) return false;
  const std::size_t verts = mesh.positions.size() / 3;
  if (mesh.uvs.size() != verts * 2) return false;
  if (!mat.unlit && mesh.normals.size() != verts * 3) return false;  // Lit exige normales
  if (boundRadius > 0) {
    // Row-major + columna-vector: traslación en columna 3.
    const math::Vec3f center{model.m[3], model.m[7], model.m[11]};
    if (!camera_.frustum().testSphere(center, boundRadius)) {
      ++stats_.culled;
      return true;  // descartado: éxito sin dibujar
    }
  }
  if (overBudget()) return true;
  colorScratch_.resize(verts * 4);
  const auto q = [](float v) -> std::uint8_t {
    return static_cast<std::uint8_t>(math::clampf(v, 0.0f, 1.0f) * 255.0f + 0.5f);
  };
  for (std::size_t i = 0; i < verts; ++i) {
    colorScratch_[i * 4 + 0] = q(mat.albedo.x);
    colorScratch_[i * 4 + 1] = q(mat.albedo.y);
    colorScratch_[i * 4 + 2] = q(mat.albedo.z);
    colorScratch_[i * 4 + 3] = q(mat.albedo.w);
  }
  const math::Mat4f mvp = viewProj_ * model;
  hal::MaterialState ms;
  ms.albedo = mat.albedo;
  ms.emissive = mat.emissive;
  ms.metallic = mat.metallic;
  ms.roughness = mat.roughness;
  gfx_->drawIndexed(mesh.positions, mesh.normals, mesh.uvs, colorScratch_, mesh.indices,
                    hal::kInvalidTexture, mvp, ms,
                    mat.unlit ? hal::DrawMode::Unlit : hal::DrawMode::Lit);
  ++stats_.draws;
  stats_.triangles += static_cast<std::uint32_t>(mesh.indices.size() / 3);
  return true;
}

bool Renderer::drawSky() {
  if (!inFrame_) return false;
  if (overBudget()) return true;
  // Triángulo fullscreen en NDC con degradado por vértice (cenit/horizonte):
  // funciona en cualquier backend (incl. unlit), sin magia del driver.
  static const float kPos[9] = {-1, -1, 0.99999f, 3, -1, 0.99999f, -1, 3, 0.99999f};
  static const float kUv[6] = {0, 0, 2, 0, 0, 2};
  static const std::uint32_t kIdx[3] = {0, 1, 2};
  const auto q = [](float v) -> std::uint8_t {
    return static_cast<std::uint8_t>(math::clampf(v, 0.0f, 1.0f) * 255.0f + 0.5f);
  };
  const std::uint8_t kCol[12] = {
      q(skyBottom_.x), q(skyBottom_.y), q(skyBottom_.z), 255,  // abajo-izq
      q(skyBottom_.x), q(skyBottom_.y), q(skyBottom_.z), 255,  // abajo-der
      q(skyTop_.x),    q(skyTop_.y),    q(skyTop_.z),    255,  // arriba
  };
  const math::Mat4f ident = math::Mat4f::identity();
  gfx_->drawIndexed({kPos, 9}, {}, {kUv, 6}, {kCol, 12}, {kIdx, 3}, hal::kInvalidTexture,
                    ident, hal::MaterialState{}, hal::DrawMode::Unlit);
  ++stats_.draws;
  ++stats_.triangles;
  return true;
}

bool Renderer::drawParticles(const ParticlePool& pool) {
  if (!inFrame_) return false;
  if (pool.alive() == 0) return true;
  if (overBudget()) return true;
  // Batch: un quad billboard por partícula orientado con la vista.
  // Right/up = filas 0 y 1 de la matriz view (row-major).
  const math::Mat4f& v = camera_.view();
  const math::Vec3f right{v.m[0], v.m[1], v.m[2]};
  const math::Vec3f up{v.m[4], v.m[5], v.m[6]};
  const auto& parts = pool.particles();
  vertScratch_.resize(parts.size() * 12);
  uvScratch_.resize(parts.size() * 8);
  colorScratch_.resize(parts.size() * 16);
  idxScratch_.resize(parts.size() * 6);
  for (std::size_t i = 0; i < parts.size(); ++i) {
    const Particle& p = parts[i];
    const float hs = p.size * 0.5f;
    const math::Vec3f c = p.position;
    const math::Vec3f corners[4] = {
        c - right * hs - up * hs, c + right * hs - up * hs,
        c + right * hs + up * hs, c - right * hs + up * hs,
    };
    for (int k = 0; k < 4; ++k) {
      vertScratch_[i * 12 + k * 3 + 0] = corners[k].x;
      vertScratch_[i * 12 + k * 3 + 1] = corners[k].y;
      vertScratch_[i * 12 + k * 3 + 2] = corners[k].z;
    }
    const float uvs[8] = {0, 0, 1, 0, 1, 1, 0, 1};
    for (int k = 0; k < 8; ++k) uvScratch_[i * 8 + k] = uvs[k];
    const float life01 =
        p.maxLife > 0 ? math::clampf(p.life / p.maxLife, 0.0f, 1.0f) : 0.0f;
    const std::uint8_t a =
        static_cast<std::uint8_t>(((p.color >> 24) & 0xFF) * life01 + 0.5f);
    for (int k = 0; k < 4; ++k) {
      colorScratch_[i * 16 + k * 4 + 0] = static_cast<std::uint8_t>((p.color >> 24) & 0xFF);
      colorScratch_[i * 16 + k * 4 + 1] = static_cast<std::uint8_t>((p.color >> 16) & 0xFF);
      colorScratch_[i * 16 + k * 4 + 2] = static_cast<std::uint8_t>((p.color >> 8) & 0xFF);
      colorScratch_[i * 16 + k * 4 + 3] = a;  // alfa modulado por vida
    }
    const std::uint32_t b = static_cast<std::uint32_t>(i * 4);
    idxScratch_[i * 6 + 0] = b;
    idxScratch_[i * 6 + 1] = b + 1;
    idxScratch_[i * 6 + 2] = b + 2;
    idxScratch_[i * 6 + 3] = b;
    idxScratch_[i * 6 + 4] = b + 2;
    idxScratch_[i * 6 + 5] = b + 3;
  }
  gfx_->drawIndexed(vertScratch_, {}, uvScratch_, colorScratch_, idxScratch_,
                    hal::kInvalidTexture, viewProj_, hal::MaterialState{},
                    hal::DrawMode::Unlit);
  ++stats_.draws;
  stats_.triangles += static_cast<std::uint32_t>(parts.size() * 2);
  return true;
}

bool Renderer::drawQuad2D(float x, float y, float w, float h, std::uint32_t rgba) {
  if (!inFrame_) return false;
  if (w <= 0 || h <= 0 || fbW_ == 0 || fbH_ == 0) return false;
  // Píxeles (origen arriba-izq) -> NDC.
  const float x0 = (x / fbW_) * 2.0f - 1.0f;
  const float x1 = ((x + w) / fbW_) * 2.0f - 1.0f;
  const float y0 = 1.0f - (y / fbH_) * 2.0f;
  const float y1 = 1.0f - ((y + h) / fbH_) * 2.0f;
  const float pos[12] = {x0, y0, 0, x1, y0, 0, x1, y1, 0, x0, y1, 0};
  const float uv[8] = {0, 0, 1, 0, 1, 1, 0, 1};
  const std::uint32_t idx[6] = {0, 1, 2, 0, 2, 3};
  std::uint8_t col[16];
  for (int k = 0; k < 4; ++k) {
    col[k * 4 + 0] = static_cast<std::uint8_t>((rgba >> 24) & 0xFF);
    col[k * 4 + 1] = static_cast<std::uint8_t>((rgba >> 16) & 0xFF);
    col[k * 4 + 2] = static_cast<std::uint8_t>((rgba >> 8) & 0xFF);
    col[k * 4 + 3] = static_cast<std::uint8_t>(rgba & 0xFF);
  }
  const math::Mat4f ident = math::Mat4f::identity();
  gfx_->drawIndexed({pos, 12}, {}, {uv, 8}, {col, 16}, {idx, 6}, hal::kInvalidTexture,
                    ident, hal::MaterialState{}, hal::DrawMode::Unlit);
  ++stats_.draws;
  stats_.triangles += 2;
  return true;
}

hal::TextureId Renderer::createTexture(std::uint32_t w, std::uint32_t h,
                                       std::span<const std::uint8_t> rgba) {
  if (!ready_ || !gfx_) return hal::kInvalidTexture;
  return gfx_->createTexture2D(w, h, hal::TextureFormat::Rgba8, rgba);
}

void Renderer::destroyTexture(hal::TextureId t) {
  if (ready_ && gfx_ && t != hal::kInvalidTexture) gfx_->destroyTexture(t);
}

bool Renderer::drawTexturedQuad2D(hal::TextureId tex, float x, float y, float w, float h) {
  if (!inFrame_ || tex == hal::kInvalidTexture) return false;
  if (w <= 0 || h <= 0 || fbW_ == 0 || fbH_ == 0) return false;
  const float x0 = (x / fbW_) * 2.0f - 1.0f;
  const float x1 = ((x + w) / fbW_) * 2.0f - 1.0f;
  const float y0 = 1.0f - (y / fbH_) * 2.0f;
  const float y1 = 1.0f - ((y + h) / fbH_) * 2.0f;
  const float pos[12] = {x0, y0, 0, x1, y0, 0, x1, y1, 0, x0, y1, 0};
  const float uv[8] = {0, 0, 1, 0, 1, 1, 0, 1};
  const std::uint32_t idx[6] = {0, 1, 2, 0, 2, 3};
  static const std::uint8_t kWhite[16] = {255, 255, 255, 255, 255, 255, 255, 255,
                                          255, 255, 255, 255, 255, 255, 255, 255};
  const math::Mat4f ident = math::Mat4f::identity();
  gfx_->drawIndexed({pos, 12}, {}, {uv, 8}, {kWhite, 16}, {idx, 6}, tex, ident,
                    hal::MaterialState{}, hal::DrawMode::Unlit);
  ++stats_.draws;
  stats_.triangles += 2;
  return true;
}

}  // namespace gfx
}  // namespace gta67
