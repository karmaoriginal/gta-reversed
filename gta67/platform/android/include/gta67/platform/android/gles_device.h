#pragma once

// Backend gráfico GLES3 + EGL (Android). Implementa IGraphicsDevice con un
// shader unlit mínimo (MVP + color vértice × textura), que es exactamente
// la semántica del HAL. El cielo llega como degradado por vértice (ver
// Renderer::drawSky), así que el F11 experimental se ve coherente sin UBOs.
//
// Corte experimental honesto: la ruta PBR completa (shaders.h + Frame UBO
// + niebla/luces en GPU) queda como trabajo futuro documentado; este
// backend dibuja albedo plano + texturas + blending + depth.
//
// Ciclo de vida: init() crea display+contexto+programa; setWindow() (re)crea
// la surface (APP_CMD_INIT_WINDOW) o la libera (TERM_WINDOW, nullptr).
// Sin surface, begin/end/draw son no-op seguros.

#if !defined(__ANDROID__) && !defined(GTA67_HOST_GLES_CHECK)
#error "gles_device.h solo compila en Android (NDK) o con GTA67_HOST_GLES_CHECK"
#endif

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
  void drawIndexed(std::span<const float> positions3, std::span<const float> uvs,
                   std::span<const std::uint8_t> colors4,
                   std::span<const std::uint32_t> indices, hal::TextureId tex,
                   const math::Mat4f& mvp) override;
  void clear(float r, float g, float b, float a) override;
  void beginFrame() override;
  void endFrame() override;
  hal::GfxStats stats() const override { return stats_; }
  void shutdown() override;

 private:
  bool ensureDisplay();
  bool ensureSurface();
  void destroySurface();
  bool ensureProgram();
  GLuint compileShader(GLenum type, const char* src);

  ANativeWindow* window_ = nullptr;
  EGLDisplay display_ = EGL_NO_DISPLAY;
  EGLConfig config_ = nullptr;
  EGLSurface surface_ = EGL_NO_SURFACE;
  EGLContext context_ = EGL_NO_CONTEXT;
  GLuint program_ = 0;
  GLuint vao_ = 0, vbo_ = 0, ibo_ = 0;
  GLuint whiteTex_ = 0;
  GLint uMvp_ = -1, uTex_ = -1;
  std::uint32_t width_ = 0, height_ = 0;
  std::unordered_map<hal::TextureId, GLuint> textures_;
  hal::TextureId nextTex_ = 1;
  hal::GfxStats stats_{};
  bool initialized_ = false;
  bool contextReady_ = false;
};

}  // namespace platform
}  // namespace gta67
