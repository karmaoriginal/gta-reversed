#pragma once

// Backend gráfico GLES3 + EGL (Android). Dos programas:
// - Lit: PBR de shaders.h (mesh+pbr) + UBOs Frame(0)/Points(1)/Object(2).
// - Unlit: shader mínimo (MVP + color vértice × textura) para cielo,
//   partículas, HUD y material.unlit.
// El `model` se recupera como inv(viewProj)*MVP (Mat4f::inverse, testeado).
//
// Ciclo de vida: init() crea display+contexto; setWindow() (re)crea la
// surface (APP_CMD_INIT_WINDOW) o la libera (TERM_WINDOW, nullptr).
// Sin surface, begin/end/draw son no-op seguros.

#if !defined(__ANDROID__) && !defined(GTA67_HOST_GLES_CHECK)
#error "gles_device.h solo compila en Android (NDK) o con GTA67_HOST_GLES_CHECK"
#endif

#include <string>
#include <unordered_map>

#include "gta67/hal/hal.h"

struct ANativeWindow;  // <android/native_window.h> (stubs en host-check)

#if defined(__ANDROID__)
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#else
#include "EGL/egl.h"
#include "GLES3/gl3.h"
#endif

namespace gta67 {
namespace platform {

class GlesDevice : public hal::IGraphicsDevice {
 public:
  GlesDevice();
  ~GlesDevice() override;
  GlesDevice(const GlesDevice&) = delete;
  GlesDevice& operator=(const GlesDevice&) = delete;

  void setWindow(ANativeWindow* window);
  bool hasSurface() const { return surface_ != EGL_NO_SURFACE; }

  bool init(std::uint32_t width, std::uint32_t height) override;
  void resize(std::uint32_t width, std::uint32_t height) override;
  hal::TextureId createTexture2D(std::uint32_t w, std::uint32_t h, hal::TextureFormat fmt,
                                 std::span<const std::uint8_t> rgba) override;
  void destroyTexture(hal::TextureId t) override;
  void setFrameState(const hal::FrameState& s) override;
  void drawIndexed(std::span<const float> positions3, std::span<const float> normals3,
                   std::span<const float> uvs, std::span<const std::uint8_t> colors4,
                   std::span<const std::uint32_t> indices, hal::TextureId tex,
                   const math::Mat4f& mvp, const hal::MaterialState& material,
                   hal::DrawMode mode) override;
  void clear(float r, float g, float b, float a) override;
  void beginFrame() override;
  void endFrame() override;
  hal::GfxStats stats() const override { return stats_; }
  void shutdown() override;

 private:
  bool ensureDisplay();
  bool ensureSurface();
  void destroySurface();
  bool ensurePrograms();
  void bindBlock(GLuint program, const char* name, GLuint binding);
  GLuint compileShader(GLenum type, const char* src, const char* tag, std::string* diag);
  GLuint linkProgram(GLuint vs, GLuint fs, const char* tag, std::string* diag);
  void uploadFrameUbos();
  // Franja de texto con el fallo de shader (solo si unlit vive y hubo fallo).
  void drawDiagOverlay();

  ANativeWindow* window_ = nullptr;
  EGLDisplay display_ = EGL_NO_DISPLAY;
  EGLConfig config_ = nullptr;
  EGLSurface surface_ = EGL_NO_SURFACE;
  EGLContext context_ = EGL_NO_CONTEXT;
  GLuint programLit_ = 0, programUnlit_ = 0;
  GLuint vaoLit_ = 0, vaoUnlit_ = 0, vbo_ = 0, ibo_ = 0;
  GLuint frameUbo_ = 0, pointsUbo_ = 0, objectUbo_ = 0;
  GLuint whiteTex_ = 0;
  GLint uMvp_ = -1, uTex_ = -1, uTint_ = -1, uHasTex_ = -1;  // unlit
  GLint uAlbedo_ = -1, uEmissive_ = -1, uPbr_ = -1, uAlbTex_ = -1, uHasAlb_ = -1;  // lit
  hal::FrameState frame_;
  bool frameDirty_ = true;
  std::string diagText_;  // primer fallo de shader (se pinta si unlit vive)
  hal::TextureId diagTex_ = hal::kInvalidTexture;
  std::uint32_t width_ = 0, height_ = 0;
  std::unordered_map<hal::TextureId, GLuint> textures_;
  hal::TextureId nextTex_ = 1;
  hal::GfxStats stats_{};
  bool initialized_ = false;
  bool contextReady_ = false;
  bool programsReady_ = false;
};

}  // namespace platform
}  // namespace gta67
