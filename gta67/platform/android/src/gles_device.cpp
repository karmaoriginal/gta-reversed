// Backend GLES3 + EGL. Ver gles_device.h.
// Lit: mesh+pbr de gfx::shaders + UBOs Frame(0)/Points(1)/Object(2).
// Unlit: unlit de gfx::shaders (MVP implícito: uModel recuperado + frame).

#if !defined(__ANDROID__) && !defined(GTA67_HOST_GLES_CHECK)
#error "gles_device.cpp solo compila en Android (NDK) o con GTA67_HOST_GLES_CHECK"
#endif

#include "gta67/platform/android/gles_device.h"

#include <string>
#include <vector>

#include "gta67/core/log.h"
#include "gta67/gfx/shaders.h"
#include "gta67/gfx/uniform_pack.h"
#include "gta67/ui/font.h"

namespace gta67 {
namespace platform {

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
  // Programas y recursos GL se crean en el primer beginFrame con surface
  // (las llamadas GL exigen contexto actual).
  initialized_ = true;
  GTA67_LOG_INFO("gles: init %ux%u (ES 3.0, lit PBR + unlit)", width, height);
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

GLuint GlesDevice::compileShader(GLenum type, const char* src, const char* tag,
                                  std::string* diag) {
  // Salta blancos iniciales: #version queda en el byte 0 (drivers estrictos).
  const char* p = src;
  while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') ++p;
  const GLuint sh = glCreateShader(type);
  glShaderSource(sh, 1, &p, nullptr);
  glCompileShader(sh);
  GLint ok = 0;
  glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetShaderiv(sh, GL_INFO_LOG_LENGTH, &len);
    std::string log(len > 0 ? static_cast<std::size_t>(len) : 1, '\0');
    glGetShaderInfoLog(sh, len, nullptr, log.data());
    GTA67_LOG_ERROR("gles: %s compile: %s", tag, log.c_str());
    if (diag && diag->empty()) *diag = std::string(tag) + " COMPILE FAIL: " + log;
    glDeleteShader(sh);
    return 0;
  }
  return sh;
}

GLuint GlesDevice::linkProgram(GLuint vs, GLuint fs, const char* tag, std::string* diag) {
  const GLuint p = glCreateProgram();
  glAttachShader(p, vs);
  glAttachShader(p, fs);
  glLinkProgram(p);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetProgramiv(p, GL_INFO_LOG_LENGTH, &len);
    std::string log(len > 0 ? static_cast<std::size_t>(len) : 1, '\0');
    glGetProgramInfoLog(p, len, nullptr, log.data());
    GTA67_LOG_ERROR("gles: %s link: %s", tag, log.c_str());
    if (diag && diag->empty()) *diag = std::string(tag) + " LINK FAIL: " + log;
    glDeleteProgram(p);
    return 0;
  }
  return p;
}

void GlesDevice::bindBlock(GLuint program, const char* name, GLuint binding) {
  const GLuint idx = glGetUniformBlockIndex(program, name);
  if (idx != GL_INVALID_INDEX) glUniformBlockBinding(program, idx, binding);
}

bool GlesDevice::ensurePrograms() {
  if (programsReady_) return true;
  // Lit y unlit son INDEPENDIENTES: si uno falla, el otro sigue renderizando
  // con fallback cruzado en drawIndexed (ver abajo). diagText_ guarda el
  // primer fallo para pintarlo en pantalla si unlit vive.
  std::string diag;
  {
    const std::string vs = gfx::meshVertSource();
    const std::string fs = gfx::pbrFragSource();
    const GLuint v = compileShader(GL_VERTEX_SHADER, vs.c_str(), "LIT-VS", &diag);
    const GLuint f = compileShader(GL_FRAGMENT_SHADER, fs.c_str(), "LIT-FS", &diag);
    if (v && f) {
      programLit_ = linkProgram(v, f, "LIT", &diag);  // consume v/f siempre
    } else {
      if (v) glDeleteShader(v);
      if (f) glDeleteShader(f);
    }
  }
  {
    const std::string vs = gfx::unlitVertSource();
    const std::string fs = gfx::unlitFragSource();
    const GLuint v = compileShader(GL_VERTEX_SHADER, vs.c_str(), "UNLIT-VS", &diag);
    const GLuint f = compileShader(GL_FRAGMENT_SHADER, fs.c_str(), "UNLIT-FS", &diag);
    if (v && f) {
      programUnlit_ = linkProgram(v, f, "UNLIT", &diag);  // consume v/f siempre
    } else {
      if (v) glDeleteShader(v);
      if (f) glDeleteShader(f);
    }
  }
  if (!programLit_ && !programUnlit_) {
    setLastError(kErrGraphics + 16, "gles: no usable program");
    return false;
  }
  // Bindings fijos (uniform_pack.h): Frame=0, Points=1, Object=2.
  if (programLit_) {
    bindBlock(programLit_, "Frame", 0);
    bindBlock(programLit_, "Points", 1);
    bindBlock(programLit_, "Object", 2);
    uAlbedo_ = glGetUniformLocation(programLit_, "uAlbedo");
    uEmissive_ = glGetUniformLocation(programLit_, "uEmissive");
    uPbr_ = glGetUniformLocation(programLit_, "uPbr");
    uAlbTex_ = glGetUniformLocation(programLit_, "uAlbedoTex");
    uHasAlb_ = glGetUniformLocation(programLit_, "uHasAlbedoTex");
  }
  if (programUnlit_) {
    bindBlock(programUnlit_, "Frame", 0);
    uMvp_ = glGetUniformLocation(programUnlit_, "uModel");
    uTex_ = glGetUniformLocation(programUnlit_, "uTex");
    uTint_ = glGetUniformLocation(programUnlit_, "uTint");
    uHasTex_ = glGetUniformLocation(programUnlit_, "uHasTex");
  }

  glGenBuffers(1, &frameUbo_);
  glBindBuffer(GL_UNIFORM_BUFFER, frameUbo_);
  glBufferData(GL_UNIFORM_BUFFER, gfx::kFrameUboSize, nullptr, GL_DYNAMIC_DRAW);
  glGenBuffers(1, &pointsUbo_);
  glBindBuffer(GL_UNIFORM_BUFFER, pointsUbo_);
  glBufferData(GL_UNIFORM_BUFFER, gfx::kPointsUboSize, nullptr, GL_DYNAMIC_DRAW);
  glGenBuffers(1, &objectUbo_);
  glBindBuffer(GL_UNIFORM_BUFFER, objectUbo_);
  glBufferData(GL_UNIFORM_BUFFER, gfx::kObjectUboSize, nullptr, GL_DYNAMIC_DRAW);
  glBindBufferBase(GL_UNIFORM_BUFFER, 0, frameUbo_);
  glBindBufferBase(GL_UNIFORM_BUFFER, 1, pointsUbo_);
  glBindBufferBase(GL_UNIFORM_BUFFER, 2, objectUbo_);

  // VAO lit: pos(0) 3f + normal(1) 3f + uv(2) 2f, stride 32.
  glGenVertexArrays(1, &vaoLit_);
  glGenVertexArrays(1, &vaoUnlit_);
  glGenBuffers(1, &vbo_);
  glGenBuffers(1, &ibo_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  // OJO: ELEMENT_ARRAY_BUFFER es estado del VAO: hay que atarlo con cada
  // VAO enlazado (antes se ataba al VAO 0 por defecto y los primeros draws
  // de cada modo fallaban).
  glBindVertexArray(vaoLit_);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 32, reinterpret_cast<void*>(12));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 32, reinterpret_cast<void*>(24));
  // VAO unlit: pos(0) 3f + uv(2) 2f + color(3) 4ub, stride 24.
  glBindVertexArray(vaoUnlit_);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 24, reinterpret_cast<void*>(12));
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, 24, reinterpret_cast<void*>(20));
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
  programsReady_ = true;
  frameDirty_ = true;
  diagText_ = diag;
  GTA67_LOG_INFO("gles: programs ready (lit=%u unlit=%u)%s", programLit_, programUnlit_,
                 diag.empty() ? "" : " PARTIAL");
  return true;
}

void GlesDevice::uploadFrameUbos() {
  std::uint8_t frame[gfx::kFrameUboSize]{};
  gfx::packFrameUbo(frame_, frame);
  std::uint8_t points[gfx::kPointsUboSize]{};
  gfx::packPointsUbo(frame_, points);
  glBindBuffer(GL_UNIFORM_BUFFER, frameUbo_);
  glBufferSubData(GL_UNIFORM_BUFFER, 0, gfx::kFrameUboSize, frame);
  glBindBuffer(GL_UNIFORM_BUFFER, pointsUbo_);
  glBufferSubData(GL_UNIFORM_BUFFER, 0, gfx::kPointsUboSize, points);
  frameDirty_ = false;
}

hal::TextureId GlesDevice::createTexture2D(std::uint32_t w, std::uint32_t h,
                                           hal::TextureFormat fmt,
                                           std::span<const std::uint8_t> rgba) {
  const std::size_t bpp = fmt == hal::TextureFormat::Rgba8 ? 4 : 3;
  if (w == 0 || h == 0 || rgba.size() != static_cast<std::size_t>(w) * h * bpp)
    return hal::kInvalidTexture;
  if (!contextReady_ || !programsReady_) return hal::kInvalidTexture;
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

void GlesDevice::setFrameState(const hal::FrameState& s) {
  frame_ = s;
  frameDirty_ = true;
}

void GlesDevice::drawIndexed(std::span<const float> positions3, std::span<const float> normals3,
                             std::span<const float> uvs, std::span<const std::uint8_t> colors4,
                             std::span<const std::uint32_t> indices, hal::TextureId tex,
                             const math::Mat4f& mvp, const hal::MaterialState& material,
                             hal::DrawMode mode) {
  if (!initialized_ || surface_ == EGL_NO_SURFACE || !programsReady_) return;  // no-op seguro
  if (positions3.size() % 3 != 0 || uvs.size() % 2 != 0 || colors4.size() % 4 != 0 ||
      indices.size() % 3 != 0 || positions3.size() / 3 != uvs.size() / 2 ||
      positions3.size() / 3 != colors4.size() / 4) {
    setLastError(kErrGraphics + 2, "drawIndexed: inconsistent vertex spans");
    return;
  }
  const std::size_t verts = positions3.size() / 3;
  // Fallback cruzado: cada draw usa su programa si vive, si no el otro.
  // (Lit->unlit pierde PBR pero conserva color por vertice; unlit->lit
  // sintetiza normales +Z y usa el albedo del material.)
  const bool wantLit = mode == hal::DrawMode::Lit;
  const bool useLit = wantLit ? (programLit_ != 0) : (programUnlit_ == 0 && programLit_ != 0);
  if (useLit ? (programLit_ == 0) : (programUnlit_ == 0)) return;
  std::vector<float> synthNormals;
  std::span<const float> normals = normals3;
  if (useLit) {
    if (wantLit) {
      if (normals3.size() != positions3.size()) {
        setLastError(kErrGraphics + 6, "drawIndexed: lit requires normals");
        return;
      }
    } else {
      synthNormals.assign(positions3.size(), 0.0f);
      for (std::size_t i = 2; i < synthNormals.size(); i += 3) synthNormals[i] = 1.0f;
      normals = synthNormals;
    }
  }
  for (auto i : indices) {
    if (i >= verts) {
      setLastError(kErrGraphics + 4, "drawIndexed: index out of range");
      return;
    }
  }
  GLuint glTex = whiteTex_;
  bool hasTex = false;
  if (tex != hal::kInvalidTexture) {
    const auto it = textures_.find(tex);
    if (it == textures_.end()) {
      setLastError(kErrGraphics + 3, "drawIndexed: unknown texture");
      return;
    }
    glTex = it->second;
    hasTex = true;
  }
  if (frameDirty_) uploadFrameUbos();

  // model = inv(viewProj) * MVP (inversa testeada en host, math::Inverse).
  const math::Mat4f model = math::Mat4f::inverse(frame_.viewProj) * mvp;
  if (useLit) {
    std::uint8_t obj[gfx::kObjectUboSize]{};
    gfx::packObjectUbo(model, obj);
    glBindBuffer(GL_UNIFORM_BUFFER, objectUbo_);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, gfx::kObjectUboSize, obj);
  }

  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)), indices.data(),
               GL_DYNAMIC_DRAW);
  if (useLit) {
    // Intercala pos/normal/uv -> VBO (stride 32).
    std::vector<std::uint8_t> packed(verts * 32);
    for (std::size_t v = 0; v < verts; ++v) {
      float* f = reinterpret_cast<float*>(packed.data() + v * 32);
      f[0] = positions3[v * 3 + 0];
      f[1] = positions3[v * 3 + 1];
      f[2] = positions3[v * 3 + 2];
      f[3] = normals[v * 3 + 0];
      f[4] = normals[v * 3 + 1];
      f[5] = normals[v * 3 + 2];
      f[6] = uvs[v * 2 + 0];
      f[7] = uvs[v * 2 + 1];
    }
    glUseProgram(programLit_);
    glBindVertexArray(vaoLit_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(packed.size()), packed.data(),
                 GL_DYNAMIC_DRAW);
    glUniform4f(uAlbedo_, material.albedo.x, material.albedo.y, material.albedo.z,
                material.albedo.w);
    glUniform3f(uEmissive_, material.emissive.x, material.emissive.y, material.emissive.z);
    glUniform3f(uPbr_, material.metallic, material.roughness,
                static_cast<float>(frame_.pointCount));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, glTex);
    glUniform1i(uAlbTex_, 0);
    glUniform1i(uHasAlb_, hasTex ? 1 : 0);
  } else {
    // Intercala pos/uv/color -> VBO (stride 24); uModel row-major (transpose).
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
    glUseProgram(programUnlit_);
    glBindVertexArray(vaoUnlit_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(packed.size()), packed.data(),
                 GL_DYNAMIC_DRAW);
    glUniformMatrix4fv(uMvp_, 1, GL_TRUE, model.m);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, glTex);
    glUniform1i(uTex_, 0);
    glUniform1i(uHasTex_, hasTex ? 1 : 0);
    glUniform4f(uTint_, 1.0f, 1.0f, 1.0f, 1.0f);  // color ya viene por vértice
  }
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
  if (!ensurePrograms()) return;
  glViewport(0, 0, static_cast<GLsizei>(width_), static_cast<GLsizei>(height_));
}

void GlesDevice::endFrame() {
  if (!initialized_ || surface_ == EGL_NO_SURFACE) return;
  // Diagnóstico fail-visible: sin logcat a mano, el color delata la etapa.
  // Rojo = NINGÚN programa sirve (draws en no-op).
  // Magenta = frame sin draws aceptados por el backend.
  // Si unlit vive pero hubo un fallo, se pinta el log encima (ver overlay).
  if (!programsReady_) {
    glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
  } else if (stats_.drawCalls == 0) {
    glClearColor(1.0f, 0.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
  } else if (!diagText_.empty() && programUnlit_ != 0) {
    drawDiagOverlay();
  }
  eglSwapBuffers(display_, surface_);
}

void GlesDevice::drawDiagOverlay() {
  // Rasteriza diagText_ una sola vez (42x8 celdas de 6x8 px, fuente 5x7).
  if (diagTex_ == hal::kInvalidTexture) {
    constexpr int kCols = 42, kRows = 8, kCw = 6, kCh = 8;
    std::vector<std::string> lines{""};
    for (char c : diagText_) {
      if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
      if (c == '\t') c = ' ';
      if (c == '\n' || c == '\r') {
        if (lines.size() < static_cast<std::size_t>(kRows)) lines.emplace_back();
        continue;
      }
      if (static_cast<unsigned char>(c) < 32) continue;
      if (lines.back().size() >= static_cast<std::size_t>(kCols)) {
        if (lines.size() >= static_cast<std::size_t>(kRows)) break;
        lines.emplace_back();
      }
      lines.back().push_back(c);
    }
    const int w = kCols * kCw, h = kRows * kCh;
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(w * h * 4), 0);
    for (std::size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255;  // fondo opaco
    for (std::size_t r = 0; r < lines.size(); ++r) {
      for (std::size_t c = 0; c < lines[r].size(); ++c) {
        const ui::Glyph* g = ui::findGlyph(lines[r][c]);
        for (int gy = 0; gy < ui::kGlyphH; ++gy)
          for (int gx = 0; gx < ui::kGlyphW; ++gx) {
            if (g->rows[gy][gx] != '#') continue;
            const int px = static_cast<int>(c) * kCw + gx;
            const int py = static_cast<int>(r) * kCh + gy;
            std::uint8_t* d = rgba.data() + static_cast<std::size_t>(py * w + px) * 4;
            d[0] = d[1] = d[2] = 255;
          }
      }
    }
    diagTex_ = createTexture2D(static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h),
                               hal::TextureFormat::Rgba8, rgba);
    if (diagTex_ == hal::kInvalidTexture) return;
  }
  const auto it = textures_.find(diagTex_);
  if (it == textures_.end()) return;
  // Quad NDC (franja superior) con uModel = inv(VP): clip = pos directo.
  static const float kPos[12] = {-0.95f, 0.35f, 0.0f, 0.95f,  0.35f, 0.0f,
                                 0.95f,  0.95f, 0.0f, -0.95f, 0.95f, 0.0f};
  static const float kUv[8] = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
  static const std::uint32_t kIdx[6] = {0, 1, 2, 0, 2, 3};
  std::uint8_t packed[4 * 24];
  for (int v = 0; v < 4; ++v) {
    float* f = reinterpret_cast<float*>(packed + v * 24);
    f[0] = kPos[v * 3 + 0];
    f[1] = kPos[v * 3 + 1];
    f[2] = kPos[v * 3 + 2];
    f[3] = kUv[v * 2 + 0];
    f[4] = kUv[v * 2 + 1];
    packed[v * 24 + 20] = packed[v * 24 + 21] = packed[v * 24 + 22] = packed[v * 24 + 23] = 255;
  }
  glUseProgram(programUnlit_);
  glBindVertexArray(vaoUnlit_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(packed), packed, GL_DYNAMIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(kIdx), kIdx, GL_DYNAMIC_DRAW);
  const math::Mat4f invVp = math::Mat4f::inverse(frame_.viewProj);
  glUniformMatrix4fv(uMvp_, 1, GL_TRUE, invVp.m);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, it->second);
  glUniform1i(uTex_, 0);
  glUniform1i(uHasTex_, 1);
  glUniform4f(uTint_, 1.0f, 1.0f, 1.0f, 1.0f);
  glDisable(GL_DEPTH_TEST);  // el overlay siempre encima
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
  glEnable(GL_DEPTH_TEST);
  stats_.drawCalls++;
}

void GlesDevice::shutdown() {
  if (display_ != EGL_NO_DISPLAY) {
    eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    for (GLuint p : {programLit_, programUnlit_})
      if (p != 0) glDeleteProgram(p);
    for (GLuint v : {vaoLit_, vaoUnlit_})
      if (v != 0) glDeleteVertexArrays(1, &v);
    for (GLuint b : {vbo_, ibo_, frameUbo_, pointsUbo_, objectUbo_})
      if (b != 0) glDeleteBuffers(1, &b);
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
  programLit_ = programUnlit_ = vaoLit_ = vaoUnlit_ = vbo_ = ibo_ = 0;
  frameUbo_ = pointsUbo_ = objectUbo_ = whiteTex_ = 0;
  diagTex_ = hal::kInvalidTexture;
  diagText_.clear();
  initialized_ = false;
  contextReady_ = false;
  programsReady_ = false;
}

}  // namespace platform
}  // namespace gta67
