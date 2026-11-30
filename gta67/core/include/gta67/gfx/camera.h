#pragma once

// Cámara perspectiva + frustum (planos normalizados) + tests de culling.

#include "gta67/math/vec.h"

namespace gta67 {
namespace gfx {

struct Plane {
  math::Vec3f normal{0, 1, 0};
  float d = 0.0f;  // dot(n,p) + d >= 0 => dentro
  float distance(math::Vec3f p) const { return math::dot(normal, p) + d; }
};

struct Frustum {
  Plane planes[6];  // izq, der, abajo, arriba, near, far
  bool testSphere(math::Vec3f center, float radius) const;
  bool testAabb(math::Vec3f mn, math::Vec3f mx) const;
};

class Camera {
 public:
  void setPerspective(float fovYDeg, float aspect, float zNear, float zFar);
  void lookAt(const math::Vec3f& eye, const math::Vec3f& center, const math::Vec3f& up);

  const math::Mat4f& view() const { return view_; }
  const math::Mat4f& proj() const { return proj_; }
  math::Mat4f viewProj() const { return proj_ * view_; }
  const math::Vec3f& position() const { return position_; }

  Frustum frustum() const;

 private:
  math::Mat4f view_, proj_;
  math::Vec3f position_{};
};

}  // namespace gfx
}  // namespace gta67
