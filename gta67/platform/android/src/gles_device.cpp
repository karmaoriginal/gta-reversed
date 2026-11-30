// Backend GLES3 + EGL. Ver gles_device.h (corte experimental: unlit).

#if !defined(__ANDROID__) && !defined(GTA67_HOST_GLES_CHECK)
#error "gles_device.cpp solo compila en Android (NDK) o con GTA67_HOST_GLES_CHECK"
#endif

#include "gta67/platform/android/gles_device.h"

#include <string>
#include <vector>

#include "gta67/core/log.h"

namespace gta67 {
namespace platform {
namespace {

// Unlit mínimo: mismas locations que shaders.h (aPos 0, aUV 2, aColor 3).
constexpr const char* kVert = R"GLSL(
#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;
uniform mat4 uMVP;
out vec2 vUV;
out vec4 vColor;
void main() {
  vUV = aUV;
  vColor = aColor;
  gl_Position = uMVP * vec4(aPos, 1.0);
}
)GLSL";

constexpr const char* kFrag = R"GLSL(
#version 300 es
precision mediump float;
in vec2 vUV;
in vec4 vColor;
uniform sampler2D uTex;
out vec4 oColor;
void main() {
  oColor = texture(uTex, vUV) * vColor;
}
)GLSL";

}  // namespace

GlesDevice::GlesDevice() = default;

GlesDevice::~GlesDevice() { shutdown(); }

void GlesDevice::setWindow(ANativeWindow* window) {
  if (window == window_ && (window == nullptr || surface_ != EGL_NO_SURFACE)) return;
  window_ = window;
  destroySurface();  // la surface se recrea en el próximo beginFrame
}

bool GlesDevice::init(std::uint32_t width, std::uint32_t height) {
  if (initialized_) return true;
  if (width == 0 || height == 0) {
    setLastError(kErrGraphics + 10, "gles: bad size");
    return false;
  }
  width_ = width;
  height_ = height;
  if (!ensureDisplay()) return false;
  // Programa y recursos GL se crean en el primer beginFrame con surface
  // (las llamadas GL exigen contexto actual).
  initialized_ = true;
  GTA67_LOG_INFO("gles: init %ux%u (ES 3.0, unlit)", width, height);
  return true;
}

void GlesDevice::resize(std::uint32_t width, std::uint32_t height) {
  if (width == 0 || height == 0) return;
  width_ = width;
  height_ = height;
}

bool GlesDevice::ensureDisplay() {
  if (contextReady_) return true;
  display_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (display_ == EGL_NO_DISPLAY) {
    setLastError(kErrGraphics + 11, "gles: eglGetDisplay");
    return false;
  }
  EGLint major = 0, minor = 0;
  if (eglInitialize(display_, &major, &minor) == EGL_FALSE) {
    setLastError(kErrGraphics + 12, "gles: eglInitialize");
    return false;
  }
  const EGLint cfgAttribs[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                               EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
                               EGL_RED_SIZE,        8,
                               EGL_GREEN_SIZE,      8,
                               EGL_BLUE_SIZE,       8,
                               EGL_ALPHA_SIZE,      8,
                               EGL_DEPTH_SIZE,      16,
                               EGL_NONE};
  EGLint numCfg = 0;
  if (eglChooseConfig(display_, cfgAttribs, &config_, 1, &numCfg) == EGL_FALSE || numCfg < 1) {
    setLastError(kErrGraphics + 13, "gles: eglChooseConfig");
    return false;
  }
  const EGLint ctxAttribs[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 0,
                               EGL_NONE};
  context_ = eglCreateContext(display_, config_, EGL_NO_CONTEXT, ctxAttribs);
  if (context_ == EGL_NO_CONTEXT) {
    setLastError(kErrGraphics + 14, "gles: eglCreateContext");
    return false;
  }
  contextReady_ = true;
  return true;
}

bool GlesDevice::ensureSurface() {
  if (surface_ != EGL_NO_SURFACE) return true;
  if (!window_ || !contextReady_) return false;
  surface_ = eglCreateWindowSurface(display_, config_, window_, nullptr);
  if (surface_ == EGL_NO_SURFACE) {
    setLastError(kErrGraphics + 15, "gles: eglCreateWindowSurface");
    return false;
  }
  eglSwapInterval(display_, 1);
  return true;
}

void GlesDevice::destroySurface() {
  if (display_ != EGL_NO_DISPLAY && surface_ != EGL_NO_SURFACE) {
    eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display_, surface_);
  }
  surface_ = EGL_NO_SURFACE;
}

GLuint GlesDevice::compileShader(GLenum type, const char* src) {
  const GLuint sh = glCreateShader(type);
  glShaderSource(sh, 1, &src, nullptr);
  glCompileShader(sh);
  GLint ok = 0;
  glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetShaderiv(sh, GL_INFO_LOG_LENGTH, &len);
    std::string log(len > 0 ? static_cast<std::size_t>(len) : 1, '\0');
    glGetShaderInfoLog(sh, len, nullptr, log.data());
    GTA67_LOG_ERROR("gles: shader compile: %s", log.c_str());
    glDeleteShader(sh);
    return 0;
  }
  return sh;
}

bool GlesDevice::ensureProgram() {
  if (program_ != 0) return true;
  const GLuint vs = compileShader(GL_VERTEX_SHADER, kVert);
  const GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFrag);
  if (!vs || !fs) {
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    setLastError(kErrGraphics + 16, "gles: shader compile failed");
    return false;
  }
  program_ = glCreateProgram();
  glAttachShader(program_, vs);
  glAttachShader(program_, fs);
  glLinkProgram(program_);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(program_, GL_LINK_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &len);
    std::string log(len > 0 ? static_cast<std::size_t>(len) : 1, '\0');
    glGetProgramInfoLog(program_, len, nullptr, log.data());
    GTA67_LOG_ERROR("gles: link: %s", log.c_str());
    glDeleteProgram(program_);
    program_ = 0;
    setLastError(kErrGraphics + 17, "gles: link failed");
    return false;
  }
  uMvp_ = glGetUniformLocation(program_, "uMVP");
  uTex_ = glGetUniformLocation(program_, "uTex");

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glGenBuffers(1, &ibo_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
  constexpr GLsizei kStride = 3 * 4 + 2 * 4 + 4;  // pos3f + uv2f + col4ub
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, kStride, reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, kStride, reinterpret_cast<void*>(12));
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, kStride, reinterpret_cast<void*>(20));
  glBindVertexArray(0);

  // Textura blanca 1x1 para draws sin textura.
  const std::uint8_t white[4] = {255, 255, 255, 255};
  glGenTextures(1, &whiteTex_);
  glBindTexture(GL_TEXTURE_2D, whiteTex_);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LEQUAL);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  return true;
}

hal::TextureId GlesDevice::createTexture2D(std::uint32_t w, std::uint32_t h,
                                           hal::TextureFormat fmt,
                                           std::span<const std::uint8_t> rgba) {
  const std::size_t bpp = fmt == hal::TextureFormat::Rgba8 ? 4 : 3;
  if (w == 0 || h == 0 || rgba.size() != static_cast<std::size_t>(w) * h * bpp)
    return hal::kInvalidTexture;
  if (!contextReady_ || program_ == 0) return hal::kInvalidTexture;
  GLuint gl = 0;
  glGenTextures(1, &gl);
  glBindTexture(GL_TEXTURE_2D, gl);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  const GLenum f = fmt == hal::TextureFormat::Rgba8 ? GL_RGBA : GL_RGB;
  glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(f), static_cast<GLsizei>(w),
               static_cast<GLsizei>(h), 0, f, GL_UNSIGNED_BYTE, rgba.data());
  const hal::TextureId id = nextTex_++;
  textures_[id] = gl;
  return id;
}

void GlesDevice::destroyTexture(hal::TextureId t) {
  const auto it = textures_.find(t);
  if (it == textures_.end()) return;
  glDeleteTextures(1, &it->second);
  textures_.erase(it);
}

void GlesDevice::drawIndexed(std::span<const float> positions3, std::span<const float> uvs,
                             std::span<const std::uint8_t> colors4,
                             std::span<const std::uint32_t> indices, hal::TextureId tex,
                             const math::Mat4f& mvp) {
  if (!initialized_ || surface_ == EGL_NO_SURFACE || program_ == 0) return;  // no-op seguro
  if (positions3.size() % 3 != 0 || uvs.size() % 2 != 0 || colors4.size() % 4 != 0 ||
      indices.size() % 3 != 0 || positions3.size() / 3 != uvs.size() / 2 ||
      positions3.size() / 3 != colors4.size() / 4) {
    setLastError(kErrGraphics + 2, "drawIndexed: inconsistent vertex spans");
    return;
  }
  GLuint glTex = whiteTex_;
  if (tex != hal::kInvalidTexture) {
    const auto it = textures_.find(tex);
    if (it == textures_.end()) {
      setLastError(kErrGraphics + 3, "drawIndexed: unknown texture");
      return;
    }
    glTex = it->second;
  }
  const std::size_t verts = positions3.size() / 3;
  for (auto i : indices) {
    if (i >= verts) {
      setLastError(kErrGraphics + 4, "drawIndexed: index out of range");
      return;
    }
  }
  // Intercala pos/uv/color -> VBO (orphaning por draw, dentro de presupuesto).
  std::vector<std::uint8_t> packed(verts * 24);
  for (std::size_t v = 0; v < verts; ++v) {
    std::uint8_t* d = packed.data() + v * 24;
    float* f = reinterpret_cast<float*>(d);
    f[0] = positions3[v * 3 + 0];
    f[1] = positions3[v * 3 + 1];
    f[2] = positions3[v * 3 + 2];
    f[3] = uvs[v * 2 + 0];
    f[4] = uvs[v * 2 + 1];
    d[20] = colors4[v * 4 + 0];
    d[21] = colors4[v * 4 + 1];
    d[22] = colors4[v * 4 + 2];
    d[23] = colors4[v * 4 + 3];
  }
  glUseProgram(program_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(packed.size()), packed.data(),
               GL_DYNAMIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)), indices.data(),
               GL_DYNAMIC_DRAW);
  // Mat4f row-major -> uniform column-major (transpose = GL_TRUE).
  glUniformMatrix4fv(uMvp_, 1, GL_TRUE, mvp.m);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, glTex);
  glUniform1i(uTex_, 0);
  glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, nullptr);
  stats_.drawCalls++;
  stats_.triangles += static_cast<std::uint32_t>(indices.size() / 3);
}

void GlesDevice::clear(float r, float g, float b, float a) {
  if (surface_ == EGL_NO_SURFACE) return;
  glClearColor(r, g, b, a);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void GlesDevice::beginFrame() {
  stats_ = hal::GfxStats{};
  if (!initialized_ || !ensureSurface()) return;
  eglMakeCurrent(display_, surface_, surface_, context_);
  if (!ensureProgram()) return;
  glViewport(0, 0, static_cast<GLsizei>(width_), static_cast<GLsizei>(height_));
}

void GlesDevice::endFrame() {
  if (!initialized_ || surface_ == EGL_NO_SURFACE) return;
  eglSwapBuffers(display_, surface_);
}

void GlesDevice::shutdown() {
  if (display_ != EGL_NO_DISPLAY) {
    eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (program_ != 0) glDeleteProgram(program_);
    if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
    if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
    if (ibo_ != 0) glDeleteBuffers(1, &ibo_);
    if (whiteTex_ != 0) glDeleteTextures(1, &whiteTex_);
    for (const auto& kv : textures_) glDeleteTextures(1, &kv.second);
  }
  textures_.clear();
  destroySurface();
  if (display_ != EGL_NO_DISPLAY) {
    if (context_ != EGL_NO_CONTEXT) eglDestroyContext(display_, context_);
    eglTerminate(display_);
  }
  display_ = EGL_NO_DISPLAY;
  config_ = nullptr;
  context_ = EGL_NO_CONTEXT;
  program_ = vao_ = vbo_ = ibo_ = whiteTex_ = 0;
  initialized_ = false;
  contextReady_ = false;
}

}  // namespace platform
}  // namespace gta67
