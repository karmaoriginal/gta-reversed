#include "mini_test.h"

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
