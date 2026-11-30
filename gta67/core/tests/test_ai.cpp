// Tests F7: peatones, tráfico y sistema de búsqueda.
#include "mini_test.h"

#include <cmath>
#include <vector>

#include "gta67/actors/ped.h"
#include "gta67/actors/traffic.h"
#include "gta67/actors/wanted.h"
#include "gta67/core/event.h"
#include "gta67/phys/body.h"
#include "gta67/phys/collide.h"

namespace {
const std::vector<gta67::phys::Aabb> kGround = {
    gta67::phys::Aabb{{-500, -1, -500}, {500, 0, 500}}};

float distXZ(const gta67::math::Vec3f& a, const gta67::math::Vec3f& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dx * dx + dz * dz);
}
}  // namespace

TEST(Ai, PedSeek) {
  gta67::actors::Ped ped(11);
  ped.spawn({0, 0.9f, 0}, 2.0f);
  ped.seek({20, 0, 0});
  for (int i = 0; i < 750; ++i) ped.update(gta67::phys::kFixedDt, kGround);  // 15 s
  EXPECT_TRUE(ped.state() == gta67::actors::PedState::Idle);
  EXPECT_TRUE((distXZ(ped.pos(), {20, 0, 0}) < 1.5f));
}

TEST(Ai, PedDeterminism) {
  gta67::actors::Ped a(42), b(42), c(43);
  a.spawn({0, 0.9f, 0});
  b.spawn({0, 0.9f, 0});
  c.spawn({0, 0.9f, 0});
  a.wander();
  b.wander();
  c.wander();
  for (int i = 0; i < 500; ++i) {
    a.update(gta67::phys::kFixedDt, kGround);
    b.update(gta67::phys::kFixedDt, kGround);
    c.update(gta67::phys::kFixedDt, kGround);
  }
  EXPECT_TRUE(a.pos().x == b.pos().x && a.pos().z == b.pos().z);
  EXPECT_TRUE(a.pos().x != c.pos().x || a.pos().z != c.pos().z);
  EXPECT_TRUE((distXZ(a.pos(), {0, 0, 0}) > 1.0f));  // deambula de verdad
}

TEST(Ai, PedFlee) {
  gta67::actors::Ped ped(5);
  ped.spawn({0, 0.9f, 0}, 2.0f);
  ped.fleeFrom({0, 0, 5});
  for (int i = 0; i < 150; ++i) ped.update(gta67::phys::kFixedDt, kGround);  // 3 s
  EXPECT_TRUE(ped.state() == gta67::actors::PedState::Flee);
  EXPECT_TRUE((distXZ(ped.pos(), {0, 0, 5}) > 8.0f));
}

TEST(Ai, Traffic) {
  using gta67::math::Vec3f;
  const std::vector<Vec3f> loop = {{96, 0, 32}, {96, 0, 96}, {32, 0, 96}, {32, 0, 32}};
  const std::vector<Vec3f> loop2 = {{96, 0, 96}, {32, 0, 96}, {32, 0, 32}, {96, 0, 32}};
  const std::vector<gta67::phys::Aabb> none;
  gta67::actors::TrafficManager tm;
  tm.addCar({32, 0, 32}, gta67::math::kPi * 0.5f, loop, 10.0f);
  tm.addCar({64, 0, 32}, gta67::math::kPi * 0.5f, loop, 10.0f);
  tm.addCar({96, 0, 32}, 0.0f, loop2, 10.0f);
  EXPECT_EQ(tm.count(), 3u);
  for (int i = 0; i < 1000; ++i) tm.update(gta67::phys::kFixedDt, none);  // 20 s
  std::size_t wpSum = tm.car(0).wp + tm.car(1).wp + tm.car(2).wp;
  EXPECT_TRUE(wpSum >= 6u);  // todos avanzan por la ruta
  float minD = 1e9f;
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = i + 1; j < 3; ++j)
      minD = std::min(minD, distXZ(tm.car(i).car.pos(), tm.car(j).car.pos()));
  EXPECT_TRUE(minD > 2.5f);  // sin colisiones entre ellos
  // Siguen la ruta: cada coche cerca de algún SEGMENTO del loop.
  auto segDist = [](const gta67::math::Vec3f& p, const gta67::math::Vec3f& a,
                    const gta67::math::Vec3f& b) {
    const float abx = b.x - a.x, abz = b.z - a.z;
    const float t = std::max(0.0f, std::min(1.0f, ((p.x - a.x) * abx + (p.z - a.z) * abz) /
                                                     (abx * abx + abz * abz)));
    return distXZ(p, {a.x + abx * t, 0, a.z + abz * t});
  };
  for (std::size_t i = 0; i < 3; ++i) {
    float best = 1e9f;
    for (std::size_t s = 0; s < loop.size(); ++s)
      best = std::min(best, segDist(tm.car(i).car.pos(), loop[s], loop[(s + 1) % loop.size()]));
    EXPECT_TRUE(best < 12.0f);
  }
  // Determinista: repetir da lo mismo bit a bit.
  gta67::actors::TrafficManager tm2;
  tm2.addCar({32, 0, 32}, gta67::math::kPi * 0.5f, loop, 10.0f);
  tm2.addCar({64, 0, 32}, gta67::math::kPi * 0.5f, loop, 10.0f);
  tm2.addCar({96, 0, 32}, 0.0f, loop2, 10.0f);
  for (int i = 0; i < 1000; ++i) tm2.update(gta67::phys::kFixedDt, none);
  EXPECT_TRUE(tm.car(0).car.pos().x == tm2.car(0).car.pos().x);
}

TEST(Ai, WantedLevels) {
  gta67::EventBus bus;
  int events = 0, last = -1;
  bus.subscribe<gta67::actors::WantedChanged>([&](const gta67::actors::WantedChanged& e) {
    ++events;
    last = e.level;
  });
  gta67::actors::Wanted w(&bus);
  EXPECT_EQ(w.level(), 0);
  w.addHeat(25.0f);
  w.update(0.1f, {0, 0, 0}, false, kGround);
  EXPECT_EQ(w.level(), 1);
  EXPECT_EQ(last, 1);
  w.addHeat(200.0f);
  w.update(0.1f, {0, 0, 0}, false, kGround);
  EXPECT_EQ(w.level(), 6);  // tope
  EXPECT_TRUE(std::fabs(w.heat() - 139.9f) < 0.01f);  // 140 menos 0.1 s visible
  for (int i = 0; i < 600; ++i) w.update(0.1f, {0, 0, 0}, true, kGround);  // 60 s oculto
  EXPECT_EQ(w.level(), 0);
  EXPECT_EQ(last, 0);
  EXPECT_TRUE(events >= 3);
  // Decaimiento visible más lento: 10 s => -10 calor.
  w.addHeat(100.0f);
  for (int i = 0; i < 100; ++i) w.update(0.1f, {0, 0, 0}, false, kGround);
  EXPECT_TRUE(std::fabs(w.heat() - 90.0f) < 0.01f);
}

TEST(Ai, Cops) {
  gta67::EventBus bus;
  gta67::actors::Wanted w(&bus);
  w.addHeat(50.0f);
  w.update(0.1f, {0, 0, 0}, false, kGround);
  EXPECT_EQ(w.level(), 2);
  EXPECT_EQ(w.activeCops(), 2u);
  const float d0 = distXZ(w.cop(0).pos(), {0, 0, 0});
  EXPECT_TRUE(d0 > 20.0f);  // aparecen en anillo
  for (int i = 0; i < 250; ++i) w.update(gta67::phys::kFixedDt, {0, 0, 0}, false, kGround);
  const float d1 = distXZ(w.cop(0).pos(), {0, 0, 0});
  EXPECT_TRUE(d1 < d0 - 5.0f);  // persiguen al jugador
  EXPECT_EQ(w.level(), 2);      // 5 s visible apenas enfría
}
