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
#include "gta67/platform/host/null_audio.h"
#include "gta67/platform/host/null_graphics.h"

namespace {
const std::vector<gta67::phys::Aabb> kGround = {
    gta67::phys::Aabb{{-500, -1, -500}, {500, 0, 500}}};

float wrapAngle(float a) {
  while (a > gta67::math::kPi) a -= 2.0f * gta67::math::kPi;
  while (a < -gta67::math::kPi) a += 2.0f * gta67::math::kPi;
  return a;
}

float distXZ(const gta67::math::Vec3f& a, const gta67::math::Vec3f& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dx * dx + dz * dz);
}

gta67::hal::PadState steerFoot(const gta67::math::Vec3f& from,
                               const gta67::math::Vec3f& target, float camH) {
  gta67::hal::PadState pad;
  const float dx = target.x - from.x, dz = target.z - from.z;
  const float d = std::sqrt(dx * dx + dz * dz);
  if (d < 0.5f) return pad;
  const float fx = std::sin(camH), fz = std::cos(camH);
  // Derecha de pantalla = (-fz, +fx). (Antes estaba negada: bug de strafe.)
  pad.leftX = (dx / d) * -fz + (dz / d) * fx;
  pad.leftY = -((dx / d) * fx + (dz / d) * fz);
  pad.sprint = d > 8.0f;
  return pad;
}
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

TEST(Game, GameAudioEngine) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::platform::NullAudio au;
  EXPECT_TRUE(au.init({22050, 2}));
  gta67::game::Game game(&fs, &null);
  game.setAudioBackend(&au, 22050, 2);
  std::string err;
  EXPECT_TRUE(game.init(320, 240, &err));

  // Camina al coche aparcado y sube.
  const gta67::math::Vec3f carPos{2.0f * 128.0f / 3.0f, 0, 100};
  int f = 0;
  for (; f < 600; ++f) {
    game.frame(1.0f / 60.0f, steerFoot(game.player().pos(), carPos, game.camHeading()));
    if (distXZ(game.player().pos(), carPos) < 3.0f) break;
  }
  EXPECT_TRUE(f < 600);
  // Mantiene enter hasta subir (un frame puede correr 0 pasos fijos).
  gta67::hal::PadState enter;
  enter.enterExit = true;
  int e = 0;
  for (; e < 60; ++e) {
    game.frame(1.0f / 60.0f, enter);
    if (game.player().mode() == gta67::game::PlayerMode::Vehicle) break;
  }
  EXPECT_TRUE(e < 60);
  EXPECT_TRUE(game.player().mode() == gta67::game::PlayerMode::Vehicle);
  EXPECT_EQ(au.played().size(), 1u);  // loop de motor
  if (!au.played().empty()) EXPECT_TRUE(au.played()[0].params.loop);

  // Acelera: el pitch sigue a la velocidad.
  gta67::hal::PadState gas;
  gas.leftY = -1.0f;
  for (int i = 0; i < 120; ++i) game.frame(1.0f / 60.0f, gas);
  EXPECT_TRUE(game.player().speed() > 1.0f);
  EXPECT_TRUE(!au.paramSets().empty());
  EXPECT_TRUE(au.paramSets().back().pitch > 0.7f);

  // Baja: el motor se detiene.
  int x = 0;
  for (; x < 60; ++x) {
    game.frame(1.0f / 60.0f, enter);
    if (game.player().mode() == gta67::game::PlayerMode::Foot) break;
  }
  EXPECT_TRUE(x < 60);
  EXPECT_TRUE(game.player().mode() == gta67::game::PlayerMode::Foot);
  EXPECT_EQ(au.stops(), 1);
  game.shutdown();
}

TEST(Game, GameAudioChimeOnPass) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::platform::NullAudio au;
  EXPECT_TRUE(au.init({22050, 2}));
  gta67::game::Game game(&fs, &null);
  game.setAudioBackend(&au, 22050, 2);
  std::string err;
  EXPECT_TRUE(game.init(320, 240, &err));
  EXPECT_TRUE(game.missions().start("paseo"));

  constexpr float kSt0 = 128.0f / 3.0f;
  constexpr float kSt1 = 2.0f * 128.0f / 3.0f;
  const gta67::math::Vec3f carPos{kSt1, 0, 100};
  const std::vector<gta67::math::Vec3f> route = {
      {kSt1, 0, 64}, {kSt1, 0, kSt0}, {kSt0, 0, kSt0}, {kSt0, 0, 64},
      {kSt0, 0, kSt1}, {kSt1, 0, kSt1}, {kSt1, 0, 100}};
  std::size_t wp = 0;
  bool enterHeld = false;
  int nonLoopBefore = 0;
  for (int i = 0; i < 2400; ++i) {
    gta67::hal::PadState pad;
    const auto ppos = game.player().pos();
    const bool inCar = game.player().mode() == gta67::game::PlayerMode::Vehicle;
    if (!inCar) {
      if (distXZ(ppos, carPos) < 3.0f) {
        pad.enterExit = !enterHeld;
        enterHeld = true;
      } else {
        pad = steerFoot(ppos, carPos, game.camHeading());
      }
    } else {
      while (wp < route.size() && distXZ(ppos, route[wp]) < 8.0f) ++wp;
      if (wp >= route.size()) wp = route.size() - 1;
      const auto tgt = route[wp];
      const float dx = tgt.x - ppos.x, dz = tgt.z - ppos.z;
      const float d = std::sqrt(dx * dx + dz * dz);
      const float diff = wrapAngle(std::atan2(dx, dz) - game.player().heading());
      // Steer>0 gira a la izquierda de pantalla: se niega (ver player.cpp).
      pad.leftX = gta67::math::clampf(-diff * 1.8f, -1.0f, 1.0f);
      bool corner = false;
      if (wp + 1 < route.size() && d < 30.0f) {
        const float nx = route[wp + 1].x - tgt.x, nz = route[wp + 1].z - tgt.z;
        const float turn = std::fabs(wrapAngle(std::atan2(nx, nz) - std::atan2(dx, dz)));
        corner = turn > 0.6f;
      }
      if (corner)
        pad.leftY = -0.15f;
      else if (d > 60.0f)
        pad.leftY = -1.0f;
      else if (d > 15.0f || wp + 1 < route.size())
        pad.leftY = -0.5f;
      else
        pad.leftY = (d > 5.0f || game.player().speed() < 0.5f) ? -0.4f : 0.5f;
    }
    if (!pad.enterExit) enterHeld = false;
    game.frame(1.0f / 60.0f, pad);
    if (game.missions().state() == gta67::game::MissionState::Passed) break;
    if (i == 2399) nonLoopBefore = -1;  // no superada a tiempo
  }
  EXPECT_TRUE(game.missions().state() == gta67::game::MissionState::Passed);
  EXPECT_TRUE(nonLoopBefore == 0);
  int loops = 0, oneShots = 0;
  for (const auto& pl : au.played()) (pl.params.loop ? loops : oneShots)++;
  EXPECT_EQ(loops, 1);          // motor
  EXPECT_TRUE(oneShots >= 1);   // campana (+posible blip de wanted)
  EXPECT_EQ(game.stats().missionsPassed, 1);
  game.shutdown();
}

TEST(Game, StrafeRightMovesScreenRight) {
  // Rumbo cámara 0: mirar +Z => derecha de pantalla = -X.
  gta67::game::Player p;
  p.spawn({0, 5, 0});
  std::vector<gta67::phys::Vehicle> noCars;
  gta67::hal::PadState idle;
  for (int i = 0; i < 60; ++i) p.update(gta67::phys::kFixedDt, idle, 0.0f, kGround, noCars);
  gta67::hal::PadState pad;
  pad.leftX = 1.0f;  // stick derecha
  for (int i = 0; i < 100; ++i) p.update(gta67::phys::kFixedDt, pad, 0.0f, kGround, noCars);
  EXPECT_TRUE(p.pos().x < -1.0f);  // -X = derecha de pantalla
  EXPECT_TRUE(std::fabs(p.pos().z) < 0.5f);
}

TEST(Game, SteerRightTurnsScreenRight) {
  // A rumbo 0 (+Z), girar a la derecha de pantalla (-X) = heading negativo.
  gta67::game::Player p;
  p.spawn({0, 0.9f, 0});
  std::vector<gta67::phys::Vehicle> cars(1);
  cars[0].teleport({2, 0, 0}, 0.0f);
  gta67::hal::PadState enter;
  enter.enterExit = true;
  p.update(gta67::phys::kFixedDt, enter, 0.0f, kGround, cars);
  EXPECT_TRUE(p.mode() == gta67::game::PlayerMode::Vehicle);
  gta67::hal::PadState drive;
  drive.leftY = -1.0f;  // gas
  drive.leftX = 1.0f;   // derecha
  for (int i = 0; i < 150; ++i) p.update(gta67::phys::kFixedDt, drive, 0.0f, kGround, cars);
  EXPECT_TRUE(cars[0].speed() > 3.0f);
  EXPECT_TRUE(p.heading() < -0.1f);  // gira a la derecha de pantalla
}

TEST(Game, CameraDragLooksRight) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::game::Game game(&fs, &null);
  EXPECT_TRUE(game.init(320, 240));
  const float h0 = game.camHeading();
  gta67::hal::PadState pad;
  pad.rightX = 1.0f;  // arrastrar derecha
  for (int i = 0; i < 60; ++i) game.frame(1.0f / 60.0f, pad);
  // Mirar a la derecha de pantalla = heading menor (forward gira hacia -X).
  EXPECT_TRUE(game.camHeading() < h0 - 0.5f);
  game.shutdown();
}

TEST(Game, CameraDragUpRaises) {
  gta67::platform::HostFileSystem fs(GTA67_TEST_ASSETS, GTA67_TEST_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::game::Game game(&fs, &null);
  EXPECT_TRUE(game.init(320, 240));
  gta67::hal::PadState idle;
  for (int i = 0; i < 60; ++i) game.frame(1.0f / 60.0f, idle);  // cae al suelo
  const float y0 = game.camera().position().y;
  gta67::hal::PadState pad;
  pad.rightY = -1.0f;  // arrastrar arriba
  for (int i = 0; i < 60; ++i) game.frame(1.0f / 60.0f, pad);
  EXPECT_TRUE(game.camera().position().y > y0 + 2.0f);
  game.shutdown();
}
