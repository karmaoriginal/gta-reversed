#include "gta67/gfx/camera.h"

namespace gta67 {
namespace gfx {

bool Frustum::testSphere(math::Vec3f center, float radius) const {
  for (const auto& pl : planes)
    if (pl.distance(center) < -radius) return false;
  return true;
}

bool Frustum::testAabb(math::Vec3f mn, math::Vec3f mx) const {
  for (const auto& pl : planes) {
    // Vértice positivo (el más favorable al plano).
    const math::Vec3f p{pl.normal.x >= 0 ? mx.x : mn.x, pl.normal.y >= 0 ? mx.y : mn.y,
                        pl.normal.z >= 0 ? mx.z : mn.z};
    if (pl.distance(p) < 0) return false;
  }
  return true;
}

void Camera::setPerspective(float fovYDeg, float aspect, float zNear, float zFar) {
  proj_ = math::Mat4f::perspective(math::degToRad(fovYDeg), aspect, zNear, zFar);
}

void Camera::lookAt(const math::Vec3f& eye, const math::Vec3f& center, const math::Vec3f& up) {
  position_ = eye;
  view_ = math::Mat4f::lookAt(eye, center, up);
}

Frustum Camera::frustum() const {
  // Extracción Gribb/Hartmann sobre VP (row-major, vectores columna).
  const math::Mat4f vp = viewProj();
  Frustum f;
  auto setPlane = [&](int i, float a, float b, float c, float d) {
    const float len = std::sqrt(a * a + b * b + c * c);
    const float s = len > 0 ? 1.0f / len : 1.0f;
    f.planes[i].normal = {a * s, b * s, c * s};
    f.planes[i].d = d * s;
  };
  const auto& m = vp.m;  // m[r*4+c]
  // filas: r0=(m0..m3), r1=(m4..m7), r2=(m8..m11), r3=(m12..m15)
  setPlane(0, m[12] + m[0], m[13] + m[1], m[14] + m[2], m[15] + m[3]);    // izq
  setPlane(1, m[12] - m[0], m[13] - m[1], m[14] - m[2], m[15] - m[3]);    // der
  setPlane(2, m[12] + m[4], m[13] + m[5], m[14] + m[6], m[15] + m[7]);    // abajo
  setPlane(3, m[12] - m[4], m[13] - m[5], m[14] - m[6], m[15] - m[7]);    // arriba
  setPlane(4, m[12] + m[8], m[13] + m[9], m[14] + m[10], m[15] + m[11]);  // near
  setPlane(5, m[12] - m[8], m[13] - m[9], m[14] - m[10], m[15] - m[11]);  // far
  return f;
}

}  // namespace gfx
}  // namespace gta67
