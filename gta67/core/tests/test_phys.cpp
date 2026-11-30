// Tests F6: colisiones, cuerpos, vehículo + integración con el mundo.
#include "mini_test.h"

#include <cmath>
#include <vector>

#include "gta67/core/event.h"
#include "gta67/phys/body.h"
#include "gta67/phys/collide.h"
#include "gta67/phys/vehicle.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/res/resources.h"
#include "gta67/res/streaming.h"
#include "gta67/world/world.h"

using gta67::math::Vec3f;
using gta67::phys::Aabb;

TEST(Phys, AabbOverlap) {
  const Aabb a{{0, 0, 0}, {2, 2, 2}};
  EXPECT_TRUE(gta67::phys::overlaps(a, a));
  EXPECT_TRUE((gta67::phys::overlaps(a, Aabb{{1, 1, 1}, {3, 3, 3}})));
  EXPECT_TRUE((gta67::phys::overlaps(a, Aabb{{2, 0, 0}, {4, 2, 2}})));  // toque cuenta
  EXPECT_FALSE((gta67::phys::overlaps(a, Aabb{{3, 0, 0}, {4, 2, 2}})));
}

TEST(Phys, RayHit) {
  const Aabb b{{4, -1, -1}, {6, 1, 1}};
  EXPECT_FLOAT_EQ(gta67::phys::rayHit(b, {0, 0, 0}, {1, 0, 0}, 100.0f), 4.0f);
  EXPECT_FLOAT_EQ(gta67::phys::rayHit(b, {0, 0, 0}, {1, 0, 0}, 2.0f), -1.0f);  // tMax
  EXPECT_FLOAT_EQ(gta67::phys::rayHit(b, {0, 5, 0}, {1, 0, 0}, 100.0f), -1.0f);
  EXPECT_FLOAT_EQ(gta67::phys::rayHit(b, {5, 0, 0}, {1, 0, 0}, 100.0f), 0.0f);  // dentro
}

TEST(Phys, SphereResolve) {
  const Aabb b{{4, -1, -1}, {6, 1, 1}};
  Vec3f pushed{0, 0, 0};
  EXPECT_FALSE(gta67::phys::sphereResolve(b, {0, 0, 0}, 1.0f, pushed));
  EXPECT_TRUE(gta67::phys::sphereResolve(b, {3.5f, 0, 0}, 1.0f, pushed));
  EXPECT_FLOAT_EQ(pushed.x, 3.0f);
  EXPECT_TRUE(gta67::phys::sphereResolve(b, {5, 0, 0}, 0.5f, pushed));  // dentro: expulsa
  EXPECT_TRUE(pushed.x <= 3.5f || pushed.x >= 6.5f || pushed.y <= -1.5f ||
              pushed.y >= 1.5f || pushed.z <= -1.5f || pushed.z >= 1.5f);
}

TEST(Phys, BodyFall) {
  const std::vector<Aabb> ground = {Aabb{{-50, -1, -50}, {50, 0, 50}}};
  gta67::phys::Body b;
  b.pos = {0, 10, 0};
  gta67::phys::stepFixed(b, {0, 0, 0}, 150, ground);  // 3 s
  EXPECT_TRUE(b.onGround);
  EXPECT_TRUE(std::fabs(b.pos.y - 0.9f) < 0.01f);
  EXPECT_FLOAT_EQ(b.vel.y, 0.0f);
  // Determinista: dos cuerpos idénticos terminan igual (bit a bit).
  gta67::phys::Body c;
  c.pos = {0, 10, 0};
  gta67::phys::stepFixed(c, {0, 0, 0}, 150, ground);
  EXPECT_TRUE(c.pos.x == b.pos.x && c.pos.y == b.pos.y && c.pos.z == b.pos.z);
}

TEST(Phys, BodyWallSlide) {
  const std::vector<Aabb> wall = {Aabb{{-50, -1, -50}, {50, 0, 50}},  // suelo
                                   Aabb{{5, 0, -50}, {6, 10, 50}}};   // muro
  gta67::phys::Body b;
  b.pos = {0, 5, 0};
  // Diagonal contra el muro: X se frena, Z avanza (deslizamiento).
  gta67::phys::stepFixed(b, {6, 0, 6}, 100, wall);
  EXPECT_TRUE(b.pos.x < 5.0f - b.half.x + 0.01f);
  EXPECT_TRUE(b.pos.z > 5.0f);
  EXPECT_FLOAT_EQ(b.vel.x, 0.0f);
}

TEST(Phys, VehicleLongitudinal) {
  gta67::phys::Vehicle v;
  const std::vector<Aabb> none;
  gta67::phys::VehicleInput in;
  in.throttle = 1.0f;
  for (int i = 0; i < 250; ++i) v.update(gta67::phys::kFixedDt, in, none);  // 5 s
  EXPECT_TRUE(v.speed() > 25.0f && v.speed() <= 30.0f);
  EXPECT_TRUE(v.pos().z > 50.0f);  // rumbo 0 => +Z
  in.throttle = -1.0f;
  for (int i = 0; i < 250; ++i) v.update(gta67::phys::kFixedDt, in, none);
  EXPECT_TRUE(v.speed() < 0.0f && v.speed() >= -8.0f);  // marcha atrás topada
}

TEST(Phys, VehicleTurn) {
  gta67::phys::Vehicle v;
  const std::vector<Aabb> none;
  v.teleport({0, 0, 0}, 0.0f);
  // Acelera hasta ~10 m/s sin girar.
  gta67::phys::VehicleInput gas;
  gas.throttle = 1.0f;
  for (int i = 0; i < 60; ++i) v.update(gta67::phys::kFixedDt, gas, none);
  EXPECT_TRUE(v.speed() > 9.0f);
  // Gira 1 s: spdF=1 => Δrumbo ≈ turnRate (2.0 rad).
  gta67::phys::VehicleInput turn;
  turn.throttle = 1.0f;
  turn.steer = 1.0f;
  const float h0 = v.heading();
  for (int i = 0; i < 50; ++i) v.update(gta67::phys::kFixedDt, turn, none);
  EXPECT_TRUE(std::fabs((v.heading() - h0) - 2.0f) < 0.15f);
  // Freno de mano gira más.
  gta67::phys::Vehicle v2;
  v2.teleport({0, 0, 0}, 0.0f);
  for (int i = 0; i < 60; ++i) v2.update(gta67::phys::kFixedDt, gas, none);
  turn.handbrake = true;
  const float g0 = v2.heading();
  for (int i = 0; i < 50; ++i) v2.update(gta67::phys::kFixedDt, turn, none);
  EXPECT_TRUE((v2.heading() - g0) > (v.heading() - h0));
  // Parado no gira.
  gta67::phys::Vehicle v3;
  gta67::phys::VehicleInput s;
  s.steer = 1.0f;
  v3.update(1.0f, s, none);
  EXPECT_FLOAT_EQ(v3.heading(), 0.0f);
}

TEST(Phys, VehicleWall) {
  gta67::phys::Vehicle v;
  v.teleport({0, 0, -20}, 0.0f);
  const std::vector<Aabb> wall = {Aabb{{-10, 0, 5}, {10, 10, 6}}};
  const std::vector<Aabb> none;
  gta67::phys::VehicleInput in;
  in.throttle = 1.0f;
  for (int i = 0; i < 300; ++i) v.update(gta67::phys::kFixedDt, in, none);
  EXPECT_TRUE(v.pos().z > 80.0f);  // sin muro recorre ~87 m en 6 s
  // Con muro: pegado a z≈5-radio, frenado por choques repetidos.
  v.teleport({0, 0, -20}, 0.0f);
  for (int i = 0; i < 300; ++i) v.update(gta67::phys::kFixedDt, in, wall);
  EXPECT_TRUE(v.pos().z < 5.0f - 2.2f + 0.5f);
  EXPECT_TRUE(v.speed() < 8.0f);
}

TEST(Phys, WorldColliders) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::res::ResourceManager res(&fs);
  gta67::EventBus bus;
  gta67::res::StreamingManager sm(&res, &bus, 64u * 1024u * 1024u, 1);
  gta67::world::World world(&res, &sm);
  world.update({0, 0, 0});
  std::vector<Aabb> cols;
  world.gatherColliders({64, 0, 64}, 200.0f, cols);
  EXPECT_TRUE(cols.size() >= 9u);
  // Suelta un cuerpo en una parcela: reposa sobre suelo o edificio.
  gta67::phys::Body b;
  b.pos = {10, 30, 10};
  world.gatherColliders(b.pos, 30.0f, cols);
  gta67::phys::stepFixed(b, {0, 0, 0}, 200, cols);
  EXPECT_TRUE(b.onGround);
  EXPECT_TRUE(b.pos.y >= 0.89f);
}
