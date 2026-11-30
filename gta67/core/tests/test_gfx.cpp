// Tests F4: BRDF, niebla, día/noche, cámara/frustum, partículas, renderer.
#include "mini_test.h"

#include <cmath>

#include "gta67/gfx/camera.h"
#include "gta67/gfx/lights.h"
#include "gta67/gfx/material.h"
#include "gta67/gfx/particles.h"
#include "gta67/gfx/renderer.h"
#include "gta67/gfx/shaders.h"
#include "gta67/platform/host/null_graphics.h"
#include "gta67/res/formats.h"

using gta67::math::Vec3f;

TEST(Gfx, Brdf) {
  // GGX: pico en incidencia normal, decae con el ángulo; áspero < especular.
  const float d0 = gta67::gfx::dGgx(1.0f, 0.2f);
  const float d1 = gta67::gfx::dGgx(0.5f, 0.2f);
  EXPECT_TRUE(d0 > d1 && d1 > 0);
  EXPECT_TRUE(gta67::gfx::dGgx(1.0f, 0.9f) < d0);
  // Fresnel: rasante -> ~1, normal -> f0.
  EXPECT_FLOAT_EQ(gta67::gfx::fSchlick(0.04f, 1.0f), 0.04f);
  EXPECT_TRUE(gta67::gfx::fSchlick(0.04f, 0.0f) > 0.99f);
  // Smith: visibilidad completa de frente, 0 rasante.
  EXPECT_TRUE(gta67::gfx::gSmith(1.0f, 1.0f, 0.5f) > 0.99f);
  EXPECT_FLOAT_EQ(gta67::gfx::gSmith(0.0f, 1.0f, 0.5f), 0.0f);
  // BRDF completa positiva y finita.
  const float b = gta67::gfx::brdfSpecular(0.9f, 0.9f, 0.9f, 0.95f, 0.3f, 0.04f);
  EXPECT_TRUE(std::isfinite(b) && b > 0);
}

TEST(Gfx, FogAndLights) {
  using gta67::gfx::Fog;
  using gta67::gfx::FogMode;
  Fog lin{FogMode::Linear, {0, 0, 0}, 0.0f, 10.0f, 110.0f};
  EXPECT_FLOAT_EQ(gta67::gfx::fogFactor(lin, 0.0f), 0.0f);
  EXPECT_FLOAT_EQ(gta67::gfx::fogFactor(lin, 60.0f), 0.5f);
  EXPECT_FLOAT_EQ(gta67::gfx::fogFactor(lin, 200.0f), 1.0f);
  Fog exp{FogMode::Exp2, {0, 0, 0}, 0.01f};
  EXPECT_FLOAT_EQ(gta67::gfx::fogFactor(exp, 0.0f), 0.0f);
  EXPECT_TRUE(gta67::gfx::fogFactor(exp, 100.0f) > 0.5f);
  Fog none{FogMode::None};
  EXPECT_FLOAT_EQ(gta67::gfx::fogFactor(none, 1e6f), 0.0f);

  gta67::gfx::LightManager lm;
  for (int i = 0; i < 4; ++i) EXPECT_TRUE(lm.addPoint({}));
  EXPECT_FALSE(lm.addPoint({}));  // presupuesto
  for (int i = 0; i < 2; ++i) EXPECT_TRUE(lm.addSpot({}));
  EXPECT_FALSE(lm.addSpot({}));
  lm.clear();
  EXPECT_EQ(lm.points().size(), 0u);
}

TEST(Gfx, DayNight) {
  gta67::gfx::DayNightCycle cyc;
  cyc.set(12.0f);
  EXPECT_TRUE(cyc.state().nightFactor < 0.1f);
  EXPECT_TRUE(cyc.state().sun.intensity > 0.8f);
  cyc.set(0.0f);
  EXPECT_TRUE(cyc.state().nightFactor > 0.9f);
  EXPECT_FLOAT_EQ(cyc.state().sun.intensity, 0.0f);
  cyc.set(6.0f);  // amanecer: sol cálido bajo
  EXPECT_TRUE(cyc.state().sun.color.x > cyc.state().sun.color.z);
  cyc.set(23.0f, 2.0f);  // 2 h/s
  cyc.update(1.0f);      // -> 01:00 (wrap)
  EXPECT_TRUE(std::fabs(cyc.state().hour - 1.0f) < 1e-4);
}

TEST(Gfx, CameraFrustum) {
  gta67::gfx::Camera cam;
  cam.setPerspective(90.0f, 1.0f, 0.1f, 100.0f);
  cam.lookAt({0, 0, 0}, {0, 0, -1}, {0, 1, 0});
  const auto fr = cam.frustum();
  EXPECT_TRUE(fr.testSphere({0, 0, -5}, 1.0f));
  EXPECT_FALSE(fr.testSphere({0, 0, 5}, 1.0f));   // detrás
  EXPECT_FALSE(fr.testSphere({0, 0, -150}, 1.0f));  // más allá del far
  EXPECT_TRUE(fr.testAabb({-1, -1, -6}, {1, 1, -4}));
  EXPECT_FALSE(fr.testAabb({50, 50, -5}, {51, 51, -4}));
}

TEST(Gfx, Particles) {
  gta67::gfx::ParticlePool pool(4);
  EXPECT_TRUE(pool.spawn({0, 0, 0}, {0, 10, 0}, 1.0f, 2.0f));
  EXPECT_TRUE(pool.spawn({0, 0, 0}, {0, 0, 0}, 0.05f, 1.0f));
  pool.update(0.1f, {0, -10, 0});
  EXPECT_EQ(pool.alive(), 1u);  // la de 0.05 s murió
  const auto& p = pool.particles()[0];
  EXPECT_FLOAT_EQ(p.velocity.y, 9.0f);  // 10 - 10*0.1
  EXPECT_FLOAT_EQ(p.position.y, 0.9f);  // semi-implícito: v nueva * dt
  for (int i = 0; i < 10; ++i) pool.spawn({0, 0, 0}, {0, 0, 0}, 1.0f, 1.0f);
  EXPECT_EQ(pool.alive(), 4u);  // tope
  pool.clear();
  EXPECT_EQ(pool.alive(), 0u);
}

TEST(Gfx, Shaders) {
  const std::string vs = gta67::gfx::meshVertSource();
  const std::string fs = gta67::gfx::pbrFragSource();
  EXPECT_TRUE(vs.find("uViewProj") != std::string::npos);
  EXPECT_TRUE(fs.find("dGgx") != std::string::npos);
  EXPECT_TRUE(fs.find("uPointCount") != std::string::npos);
  EXPECT_TRUE(gta67::gfx::skyVertSource().find("gl_Position") != std::string::npos);
  EXPECT_TRUE(gta67::gfx::particleVertSource().find("gl_PointSize") != std::string::npos);
  EXPECT_TRUE(gta67::gfx::unlitFragSource().find("uTint") != std::string::npos);
}

TEST(Gfx, Renderer) {
  gta67::platform::NullGraphics null;
  gta67::gfx::Renderer r(&null);
  std::string err;
  EXPECT_TRUE(r.init(320, 240, &err));
  EXPECT_TRUE(err.empty());

  gta67::gfx::FrameParams fp;
  fp.camera.setPerspective(90.0f, 320.0f / 240.0f, 0.1f, 100.0f);
  fp.camera.lookAt({0, 0, 5}, {0, 0, 0}, {0, 1, 0});

  gta67::res::MeshData tri;
  tri.positions = {0, 0, 0, 1, 0, 0, 0, 1, 0};
  tri.normals = {0, 0, 1, 0, 0, 1, 0, 0, 1};
  tri.uvs = {0, 0, 1, 0, 0, 1};
  tri.indices = {0, 1, 2};
  gta67::gfx::Material mat;
  const auto ident = gta67::math::Mat4f::identity();

  r.beginFrame(fp);
  EXPECT_FALSE(r.drawMesh(tri, mat, ident, 0.0f) == false);
  EXPECT_TRUE(r.drawSky());
  gta67::gfx::ParticlePool pool(8);
  pool.spawn({0, 0, 0}, {0, 0, 0}, 1.0f, 1.0f);
  EXPECT_TRUE(r.drawParticles(pool));
  EXPECT_TRUE(r.drawQuad2D(10, 10, 100, 50, 0xFF00FF00u));
  EXPECT_FALSE(r.drawQuad2D(0, 0, 0, 10, 0));  // degenerado
  // Malla tras la cámara con radio -> culling.
  const auto behind = gta67::math::Mat4f::translation({0, 0, 20});
  EXPECT_TRUE(r.drawMesh(tri, mat, behind, 1.0f));
  r.endFrame();

  EXPECT_EQ(r.stats().draws, 4u);
  EXPECT_EQ(r.stats().triangles, 1u + 1u + 2u + 2u);
  EXPECT_EQ(r.stats().culled, 1u);
  EXPECT_EQ(null.frames(), 1u);
  EXPECT_EQ(r.deviceStats().drawCalls, 4u);

  // Fuera de frame: todo falla salvo begin.
  EXPECT_FALSE(r.drawMesh(tri, mat, ident));
  EXPECT_FALSE(r.drawSky());
  r.shutdown();
  EXPECT_FALSE(r.ready());
}
