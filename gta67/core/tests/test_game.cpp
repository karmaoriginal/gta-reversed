// Tests F8: misiones, jugador y bucle Game.
#include "mini_test.h"

#include <cmath>
#include <vector>

#include "gta67/core/event.h"
#include "gta67/game/game.h"
#include "gta67/game/mission.h"
#include "gta67/game/player.h"
#include "gta67/phys/body.h"
#include "gta67/phys/collide.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/platform/host/null_graphics.h"

namespace {
const std::vector<gta67::phys::Aabb> kGround = {
    gta67::phys::Aabb{{-500, -1, -500}, {500, 0, 500}}};
}  // namespace

TEST(Game, MissionReach) {
  gta67::EventBus bus;
  int objDone = 0, passed = 0, reward = 0;
  bus.subscribe<gta67::game::ObjectiveComplete>(
      [&](const gta67::game::ObjectiveComplete&) { ++objDone; });
  bus.subscribe<gta67::game::MissionPassed>([&](const gta67::game::MissionPassed& e) {
    ++passed;
    reward = e.reward;
  });
  gta67::game::MissionManager mm(&bus);
  gta67::game::Mission m;
  m.name = "t";
  m.reward = 50;
  m.objectives = {{gta67::game::ObjectiveType::Reach, {10, 0, 0}, 2.0f, 0.0f, ""},
                  {gta67::game::ObjectiveType::Reach, {20, 0, 0}, 2.0f, 0.0f, ""}};
  mm.add(m);
  EXPECT_TRUE(mm.start("t"));
  EXPECT_FALSE(mm.start("t"));  // ya hay una activa
  gta67::game::MissionCtx ctx;
  ctx.playerPos = {0, 0, 0};
  mm.update(0.1f, ctx);
  EXPECT_EQ(mm.objectiveIndex(), 0);
  ctx.playerPos = {10, 0, 0};
  mm.update(0.1f, ctx);
  EXPECT_EQ(mm.objectiveIndex(), 1);
  EXPECT_EQ(objDone, 1);
  ctx.playerPos = {20, 0, 0};
  mm.update(0.1f, ctx);
  EXPECT_TRUE(mm.state() == gta67::game::MissionState::Passed);
  EXPECT_EQ(passed, 1);
  EXPECT_EQ(reward, 50);
  EXPECT_EQ(mm.completedCount(), 1);
}

TEST(Game, MissionFail) {
  gta67::EventBus bus;
  int failed = 0;
  bus.subscribe<gta67::game::MissionFailed>([&](const gta67::game::MissionFailed&) { ++failed; });
  gta67::game::MissionManager mm(&bus);
  gta67::game::Mission m;
  m.name = "rush";
  m.timeLimit = 1.0f;
  m.objectives = {{gta67::game::ObjectiveType::Reach, {100, 0, 0}, 2.0f, 0.0f, ""}};
  mm.add(m);
  EXPECT_TRUE(mm.start("rush"));
  gta67::game::MissionCtx ctx;
  mm.update(0.6f, ctx);
  EXPECT_TRUE(mm.state() == gta67::game::MissionState::Active);
  mm.update(0.6f, ctx);
  EXPECT_TRUE(mm.state() == gta67::game::MissionState::Failed);
  EXPECT_EQ(failed, 1);

  // TimedReach que expira también falla.
  gta67::game::Mission m2;
  m2.name = "timed";
  m2.objectives = {{gta67::game::ObjectiveType::TimedReach, {100, 0, 0}, 2.0f, 0.5f, ""}};
  mm.add(m2);
  EXPECT_TRUE(mm.start("timed"));
  mm.update(0.6f, ctx);
  EXPECT_TRUE(mm.state() == gta67::game::MissionState::Failed);
  EXPECT_EQ(failed, 2);
}

TEST(Game, MissionVehicle) {
  gta67::EventBus bus;
  gta67::game::MissionManager mm(&bus);
  gta67::game::Mission m;
  m.name = "car";
  m.objectives = {{gta67::game::ObjectiveType::EnterVehicle, {}, 0, 0, ""},
                  {gta67::game::ObjectiveType::ExitVehicle, {}, 0, 0, ""}};
  mm.add(m);
  EXPECT_TRUE(mm.start("car"));
  gta67::game::MissionCtx ctx;
  mm.update(0.1f, ctx);
  EXPECT_EQ(mm.objectiveIndex(), 0);
  ctx.inVehicle = true;
  mm.update(0.1f, ctx);
  EXPECT_EQ(mm.objectiveIndex(), 1);
  ctx.inVehicle = false;
  mm.update(0.1f, ctx);
  EXPECT_TRUE(mm.state() == gta67::game::MissionState::Passed);
}

TEST(Game, PlayerFoot) {
  gta67::game::Player p;
  p.spawn({0, 5, 0});
  std::vector<gta67::phys::Vehicle> noCars;
  gta67::hal::PadState pad;
  for (int i = 0; i < 60; ++i) p.update(gta67::phys::kFixedDt, pad, 0.0f, kGround, noCars);
  EXPECT_TRUE(p.footBody().onGround);
  pad.leftY = -1.0f;  // adelante
  for (int i = 0; i < 100; ++i) p.update(gta67::phys::kFixedDt, pad, 0.0f, kGround, noCars);
  EXPECT_TRUE(p.pos().z > 1.0f);  // rumbo 0 => +Z
  EXPECT_TRUE(p.mode() == gta67::game::PlayerMode::Foot);
  // Salto: despega y vuelve a caer.
  gta67::hal::PadState jump;
  jump.jump = true;
  p.update(gta67::phys::kFixedDt, jump, 0.0f, kGround, noCars);
  EXPECT_FALSE(p.footBody().onGround);
  gta67::hal::PadState idle;
  for (int i = 0; i < 100; ++i) p.update(gta67::phys::kFixedDt, idle, 0.0f, kGround, noCars);
  EXPECT_TRUE(p.footBody().onGround);
}

TEST(Game, PlayerEnterExit) {
  gta67::game::Player p;
  p.spawn({0, 0.9f, 0});
  std::vector<gta67::phys::Vehicle> cars(1);
  cars[0].teleport({2, 0, 0}, 0.0f);
  gta67::hal::PadState pad;
  pad.enterExit = true;
  p.update(gta67::phys::kFixedDt, pad, 0.0f, kGround, cars);
  EXPECT_TRUE(p.mode() == gta67::game::PlayerMode::Vehicle);
  EXPECT_EQ(p.vehicleIndex(), 0);
  pad.enterExit = false;  // suelta (flanco)
  p.update(gta67::phys::kFixedDt, pad, 0.0f, kGround, cars);
  EXPECT_TRUE(p.mode() == gta67::game::PlayerMode::Vehicle);
  pad.enterExit = true;  // pulsa de nuevo: baja
  p.update(gta67::phys::kFixedDt, pad, 0.0f, kGround, cars);
  EXPECT_TRUE(p.mode() == gta67::game::PlayerMode::Foot);
  const float dx = p.pos().x - cars[0].pos().x, dz = p.pos().z - cars[0].pos().z;
  EXPECT_TRUE(std::fabs(std::sqrt(dx * dx + dz * dz) - 2.5f) < 0.01f);
}

TEST(Game, VehicleCollidedFlag) {
  gta67::phys::Vehicle v;
  v.teleport({0, 0, -20}, 0.0f);
  const std::vector<gta67::phys::Aabb> wall = {gta67::phys::Aabb{{-10, 0, 5}, {10, 10, 6}}};
  const std::vector<gta67::phys::Aabb> none;
  gta67::phys::VehicleInput in;
  in.throttle = 1.0f;
  v.update(0.1f, in, none);
  EXPECT_FALSE(v.collided());
  v.teleport({0, 0, 4}, 0.0f);  // pegado al muro
  v.update(0.5f, in, wall);
  EXPECT_TRUE(v.collided());
}

TEST(Game, GameLoop) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::game::Game game(&fs, &null);
  std::string err;
  EXPECT_TRUE(game.init(320, 240, &err));
  EXPECT_TRUE(err.empty());
  EXPECT_TRUE(game.missions().start("paseo"));
  gta67::hal::PadState pad;
  pad.leftY = -1.0f;  // camina adelante 3 s
  for (int i = 0; i < 180; ++i) game.frame(1.0f / 60.0f, pad);
  EXPECT_EQ(game.stats().frames, 180u);
  EXPECT_TRUE(game.stats().simSteps >= 140u && game.stats().simSteps <= 160u);
  EXPECT_TRUE(std::fabs(game.stats().playtime - 3.0f) < 0.01f);
  EXPECT_TRUE(game.player().pos().z > 100.0f);  // avanzó desde z=100
  EXPECT_TRUE(game.player().mode() == gta67::game::PlayerMode::Foot);
  EXPECT_TRUE(game.missions().state() == gta67::game::MissionState::Active);
  game.missions().abort();
  EXPECT_TRUE(game.missions().state() == gta67::game::MissionState::Failed);
  game.shutdown();
  EXPECT_FALSE(game.ready());
}
