#include "mini_test.h"

#include <cmath>

#include "gta67/math/vec.h"

using gta67::math::Vec3f;
using gta67::math::Mat4f;

TEST(Math, Vec3Basic) {
  Vec3f a{1, 2, 3}, b{4, -1, 0};
  Vec3f c = a + b;
  EXPECT_FLOAT_EQ(c.x, 5.0f);
  EXPECT_FLOAT_EQ(c.y, 1.0f);
  EXPECT_FLOAT_EQ(c.z, 3.0f);
  EXPECT_FLOAT_EQ(gta67::math::dot(a, b), 2.0f);
  EXPECT_FLOAT_EQ(gta67::math::length(Vec3f{3, 4, 0}), 5.0f);
  Vec3f n = gta67::math::normalized(Vec3f{0, 0, 5});
  EXPECT_FLOAT_EQ(n.z, 1.0f);
  Vec3f cr = gta67::math::cross(Vec3f{1, 0, 0}, Vec3f{0, 1, 0});
  EXPECT_FLOAT_EQ(cr.z, 1.0f);
}

TEST(Math, Mat4IdentityMul) {
  Mat4f t = Mat4f::translation({5, -2, 3});
  Mat4f r = t * Mat4f::identity();
  EXPECT_FLOAT_EQ(r.at(0, 3), 5.0f);
  EXPECT_FLOAT_EQ(r.at(1, 3), -2.0f);
  EXPECT_FLOAT_EQ(r.at(2, 3), 3.0f);
  Vec3f p = gta67::math::transformPoint(t, {1, 1, 1});
  EXPECT_FLOAT_EQ(p.x, 6.0f);
  EXPECT_FLOAT_EQ(p.y, -1.0f);
  EXPECT_FLOAT_EQ(p.z, 4.0f);
  Vec3f v = gta67::math::transformVector(t, {1, 0, 0});
  EXPECT_FLOAT_EQ(v.x, 1.0f);  // sin traslación
}

TEST(Math, PerspectiveNdc) {
  Mat4f p = Mat4f::perspective(gta67::math::degToRad(90.0f), 1.0f, 1.0f, 10.0f);
  // Punto en -z=5 (centro de vista) -> NDC z predecible.
  Vec3f ndc = gta67::math::transformPoint(p, {0, 0, -5});
  EXPECT_FLOAT_EQ(ndc.x, 0.0f);
  EXPECT_FLOAT_EQ(ndc.y, 0.0f);
  // z_ndc = ((f+n)/(n-f) * -5 + 2fn/(n-f)) / 5 ; f=10,n=1 -> 0.777...
  EXPECT_TRUE(ndc.z > 0.77f && ndc.z < 0.78f);
}

TEST(Math, LookAt) {
  Mat4f v = Mat4f::lookAt({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
  Vec3f p = gta67::math::transformPoint(v, {0, 0, 0});
  EXPECT_FLOAT_EQ(p.x, 0.0f);
  EXPECT_FLOAT_EQ(p.y, 0.0f);
  EXPECT_FLOAT_EQ(p.z, -5.0f);
}

TEST(Math, Inverse) {
  using gta67::math::Mat4f;
  using gta67::math::Vec3f;
  auto isIdentity = [](const Mat4f& m, float eps) {
    for (int i = 0; i < 16; ++i) {
      const float want = (i % 5 == 0) ? 1.0f : 0.0f;
      if (std::fabs(m.m[i] - want) > eps) return false;
    }
    return true;
  };
  const Mat4f cases[] = {
      Mat4f::translation({5, -6, 7}),
      Mat4f::scaling({2, 3, 4}),
      Mat4f::rotationY(1.2f),
      Mat4f::lookAt({10, 20, 30}, {0, 0, 0}, {0, 1, 0}),
      Mat4f::perspective(1.0f, 1.5f, 0.3f, 1500.0f),
  };
  for (const auto& m : cases) {
    EXPECT_TRUE(isIdentity(Mat4f::inverse(m) * m, 1e-3f));
    EXPECT_TRUE(isIdentity(m * Mat4f::inverse(m), 1e-3f));
  }
  // Caso GLES: model = inv(VP) * (VP * model).
  const Mat4f vp = Mat4f::perspective(1.0f, 1.5f, 0.3f, 1500.0f) *
                   Mat4f::lookAt({10, 5, 10}, {0, 0, 0}, {0, 1, 0});
  const Mat4f model =
      Mat4f::translation({3, 0, 4}) * Mat4f::rotationY(0.7f) * Mat4f::scaling({2, 2, 2});
  const Mat4f rec = Mat4f::inverse(vp) * (vp * model);
  for (int i = 0; i < 16; ++i) EXPECT_TRUE(std::fabs(rec.m[i] - model.m[i]) < 0.05f);
  // Singular => identidad (no NaN).
  Mat4f zero{};
  for (float& v : zero.m) v = 0.0f;
  const Mat4f inv0 = Mat4f::inverse(zero);
  EXPECT_TRUE(isIdentity(inv0, 1e-6f));
}
