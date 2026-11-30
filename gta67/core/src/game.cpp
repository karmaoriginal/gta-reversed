#include "gta67/game/game.h"

#include <cmath>

#include "gta67/world/prims.h"

namespace gta67 {
namespace game {

Game::Game(hal::IFileSystem* fs, hal::IGraphicsDevice* gfx)
    : fs_(fs),
      gfx_(gfx),
      res_(fs),
      sm_(&res_, &bus_, 64u * 1024u * 1024u, 1),
      world_(&res_, &sm_),
      wanted_(&bus_),
      missions_(&bus_),
      renderer_(gfx) {}

bool Game::init(std::uint32_t width, std::uint32_t height, std::string* err) {
  if (!fs_ || !gfx_) {
    if (err) *err = "null fs/gfx";
    return false;
  }
  if (!renderer_.init(width, height, err)) return false;
  screenW_ = width;
  screenH_ = height;
  boxMesh_ = world::makeBoxMesh(1.0f, 1.0f, 1.0f);
  solidMat_.roughness = 0.85f;
  camera_.setPerspective(65.0f, width / static_cast<float>(height ? height : 1), 0.3f, 1500.0f);
  dayNight_.set(10.0f, 1.0f / 240.0f);  // día completo cada 4 min
  player_.spawn({64, 2, 100});
  bus_.subscribe<MissionPassed>([this](const MissionPassed& e) {
    stats_.money += e.reward;
    stats_.missionsPassed++;
    lastReward_ = e.reward;
  });
  buildSampleContent();
  world_.update(player_.pos());
  ready_ = true;
  return true;
}

void Game::shutdown() {
  hud_.release(renderer_);
  renderer_.shutdown();
  ready_ = false;
}

void Game::buildSampleContent() {
  // Vehículos aparcados cerca del spawn.
  phys::Vehicle v1, v2;
  v1.teleport({70, 0, 100}, 0.0f);
  v2.teleport({58, 0, 96}, 1.57f);
  vehicles_.push_back(v1);
  vehicles_.push_back(v2);

  // Tráfico en loop por las "avenidas" (cada 128 m hay calles).
  using math::Vec3f;
  traffic_.addCar({32, 0, 192}, 0.0f, {Vec3f{32, 0, 320}, Vec3f{160, 0, 320}, Vec3f{160, 0, 192}},
                  9.0f);
  traffic_.addCar({160, 0, 192}, 0.0f, {Vec3f{160, 0, 320}, Vec3f{32, 0, 320}, Vec3f{32, 0, 192}},
                  9.0f);

  // Peatones ambiente deambulando.
  for (int i = 0; i < 6; ++i) {
    actors::Ped p(500u + static_cast<std::uint64_t>(i));
    p.spawn({40.0f + i * 8.0f, 2.0f, 80.0f + (i % 3) * 10.0f}, 1.8f);
    p.wander();
    peds_.push_back(std::move(p));
  }

  // Misión 1: paseo con checkpoints.
  Mission tour;
  tour.name = "paseo";
  tour.reward = 100;
  tour.objectives = {
      {ObjectiveType::Reach, {32, 0, 64}, 6.0f, 0.0f, "Ve al parque"},
      {ObjectiveType::Reach, {96, 0, 64}, 6.0f, 0.0f, "Cruza a la plaza"},
      {ObjectiveType::Reach, {64, 0, 100}, 6.0f, 0.0f, "Vuelve al inicio"},
  };
  missions_.add(std::move(tour));

  // Misión 2: conductor contrarreloj.
  Mission driver;
  driver.name = "recadero";
  driver.reward = 250;
  driver.objectives = {
      {ObjectiveType::EnterVehicle, {}, 0, 0, "Sube a un coche"},
      {ObjectiveType::TimedReach, {160, 0, 256}, 8.0f, 60.0f, "Llega al puerto en 60 s"},
      {ObjectiveType::ExitVehicle, {}, 0, 0, "Baja del coche"},
  };
  missions_.add(std::move(driver));
}

void Game::frame(float dt, const hal::PadState& pad) {
  if (!ready_ || dt <= 0) return;
  if (dt > 0.25f) dt = 0.25f;  // espiral de la muerte: tope
  stats_.playtime += dt;
  dayNight_.update(dt);
  accumulator_ += dt;
  int steps = 0;
  while (accumulator_ >= phys::kFixedDt && steps < 8) {
    stepFixed(pad);
    accumulator_ -= phys::kFixedDt;
    ++steps;
    ++stats_.simSteps;
  }
  if (steps == 8) accumulator_ = 0;
  render();
}

void Game::stepFixed(const hal::PadState& pad) {
  // Cámara seguidora (tercera persona).
  camHeading_ += pad.rightX * 2.5f * phys::kFixedDt;
  const math::Vec3f pp = player_.pos();
  const math::Vec3f behind{pp.x - std::sin(camHeading_) * 9.0f, pp.y + 4.5f,
                           pp.z - std::cos(camHeading_) * 9.0f};
  camera_.lookAt(behind, {pp.x, pp.y + 1.5f, pp.z}, {0, 1, 0});

  world_.update(pp);
  std::vector<phys::Aabb> cols;
  world_.gatherColliders(pp, 60.0f, cols);

  player_.update(phys::kFixedDt, pad, camHeading_, cols, vehicles_);
  for (auto& ped : peds_) ped.update(phys::kFixedDt, cols);
  traffic_.update(phys::kFixedDt, cols);

  // Oculto si no hay polis cerca (<60 m).
  bool hidden = true;
  for (std::size_t i = 0; i < wanted_.activeCops(); ++i) {
    const float dx = wanted_.cop(i).pos().x - pp.x;
    const float dz = wanted_.cop(i).pos().z - pp.z;
    if (dx * dx + dz * dz < 3600.0f) {
      hidden = false;
      break;
    }
  }
  if (player_.mode() == PlayerMode::Vehicle && player_.vehicleIndex() >= 0 &&
      vehicles_[static_cast<std::size_t>(player_.vehicleIndex())].collided()) {
    wanted_.addHeat(4.0f);  // chocar llama la atención
  }
  wanted_.update(phys::kFixedDt, pp, hidden, cols);

  MissionCtx ctx;
  ctx.playerPos = pp;
  ctx.inVehicle = player_.mode() == PlayerMode::Vehicle;
  ctx.speed = player_.speed();
  ctx.wanted = wanted_.level();
  missions_.update(phys::kFixedDt, ctx);
  (void)lastReward_;
}

void Game::render() {
  if (!ready_) return;
  gfx::FrameParams fp;
  fp.camera = camera_;
  fp.sun = dayNight_.state().sun;
  fp.ambient = dayNight_.state().ambient;
  fp.skyTop = dayNight_.state().skyTop;
  fp.skyBottom = dayNight_.state().skyBottom;
  renderer_.beginFrame(fp);
  renderer_.drawSky();
  world_.render(renderer_, solidMat_, camera_.position());
  // Jugador.
  if (player_.mode() == PlayerMode::Foot) {
    const math::Vec3f p = player_.pos();
    const math::Mat4f m = math::Mat4f::translation({p.x - 0.0f, p.y - 0.9f, p.z}) *
                          math::Mat4f::rotationY(player_.heading()) *
                          math::Mat4f::scaling({0.8f, 1.8f, 0.8f});
    renderer_.drawMesh(boxMesh_, solidMat_, m, 2.0f);
  }
  // Vehículos.
  for (const auto& v : vehicles_) {
    const math::Mat4f m = math::Mat4f::translation(v.pos()) *
                          math::Mat4f::rotationY(v.heading()) *
                          math::Mat4f::scaling({2.0f, 1.3f, 4.2f});
    renderer_.drawMesh(boxMesh_, solidMat_, m, 4.0f);
  }
  // Tráfico.
  for (std::size_t i = 0; i < traffic_.count(); ++i) {
    const auto& c = traffic_.car(i).car;
    const math::Mat4f m = math::Mat4f::translation(c.pos()) *
                          math::Mat4f::rotationY(c.heading()) *
                          math::Mat4f::scaling({2.0f, 1.3f, 4.2f});
    renderer_.drawMesh(boxMesh_, solidMat_, m, 4.0f);
  }
  // Peatones + polis.
  for (const auto& ped : peds_) {
    const math::Vec3f p = ped.pos();
    const math::Mat4f m = math::Mat4f::translation({p.x, p.y - 0.9f, p.z}) *
                          math::Mat4f::scaling({0.8f, 1.8f, 0.8f});
    renderer_.drawMesh(boxMesh_, solidMat_, m, 2.0f);
  }
  for (std::size_t i = 0; i < wanted_.activeCops(); ++i) {
    const math::Vec3f p = wanted_.cop(i).pos();
    const math::Mat4f m = math::Mat4f::translation({p.x, p.y - 0.9f, p.z}) *
                          math::Mat4f::scaling({0.8f, 1.8f, 0.8f});
    renderer_.drawMesh(boxMesh_, solidMat_, m, 2.0f);
  }
  // HUD (redibujo a 15 Hz; la subida va solo si cambió).
  if (stats_.playtime - lastHudDraw_ >= 1.0f / 15.0f) {
    lastHudDraw_ = stats_.playtime;
    hud_.clear();
    hud_.drawStatus(stats_.money, wanted_.level(), 1.0f);
    if (const Objective* o = missions_.currentObjective()) hud_.drawObjective(o->text);
    if (player_.mode() == PlayerMode::Vehicle && player_.vehicleIndex() >= 0) {
      hud_.drawSpeed(
          std::fabs(vehicles_[static_cast<std::size_t>(player_.vehicleIndex())].speed()) * 3.6f);
    }
    {
      std::vector<ui::MapDot> dots;
      const math::Vec3f pp = player_.pos();
      for (const auto& v : vehicles_)
        dots.push_back({v.pos().x - pp.x, v.pos().z - pp.z, 0x33AAFFFFu});
      for (std::size_t i = 0; i < wanted_.activeCops(); ++i)
        dots.push_back(
            {wanted_.cop(i).pos().x - pp.x, wanted_.cop(i).pos().z - pp.z, 0xFF3333FFu});
      if (const Objective* o = missions_.currentObjective())
        if (o->type == ObjectiveType::Reach || o->type == ObjectiveType::TimedReach)
          dots.push_back({o->pos.x - pp.x, o->pos.z - pp.z, 0xFFFF33FFu});
      hud_.drawMinimap(60, 60, 44, camHeading_, dots);
    }
    hud_.drawTouchControls();
  }
  hud_.render(renderer_, screenW_, screenH_);
  renderer_.endFrame();
  ++stats_.frames;
}

}  // namespace game
}  // namespace gta67
