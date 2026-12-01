#include "gta67/game/game.h"

#include <cmath>

#include "gta67/audio/synth.h"
#include "gta67/ui/touch_layout.h"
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
  auto paint = [](gfx::Material& m, float r, float g, float b, float rough = 0.8f) {
    m.albedo = {r, g, b, 1.0f};
    m.roughness = rough;
  };
  paint(playerMat_, 0.16f, 0.55f, 0.28f);  // jugador: chaqueta verde
  paint(copMat_, 0.10f, 0.16f, 0.50f);     // polis: azul oscuro
  const float ped[4][3] = {{0.60f, 0.30f, 0.55f}, {0.75f, 0.45f, 0.20f}, {0.20f, 0.55f, 0.60f}, {0.55f, 0.50f, 0.30f}};
  for (int i = 0; i < 4; ++i) paint(pedMats_[i], ped[i][0], ped[i][1], ped[i][2]);
  const float car[6][3] = {{0.70f, 0.12f, 0.12f}, {0.15f, 0.30f, 0.70f}, {0.80f, 0.65f, 0.10f}, {0.85f, 0.85f, 0.85f}, {0.12f, 0.12f, 0.14f}, {0.15f, 0.50f, 0.25f}};
  for (int i = 0; i < 6; ++i) paint(carMats_[i], car[i][0], car[i][1], car[i][2], 0.5f);
  camera_.setPerspective(65.0f, width / static_cast<float>(height ? height : 1), 0.3f, 1500.0f);
  dayNight_.set(10.0f, 1.0f / 240.0f);  // día completo cada 4 min
  player_.spawn({2.0f * 128.0f / 3.0f, 2.0f, 95.0f});  // sobre calle (ver contenido)
  bus_.subscribe<MissionPassed>([this](const MissionPassed& e) {
    stats_.money += e.reward;
    stats_.missionsPassed++;
    lastReward_ = e.reward;
    playOneShot(chimePcm_);
  });
  bus_.subscribe<actors::WantedChanged>([this](const actors::WantedChanged& e) {
    if (e.level > lastWantedLevel_) playOneShot(blipPcm_);
    lastWantedLevel_ = e.level;
  });
  buildSampleContent();
  world_.update(player_.pos());
  ready_ = true;
  return true;
}

void Game::setAudioBackend(hal::IAudioBackend* au, std::uint32_t sampleRate,
                            std::uint16_t channels) {
  if (audio_ && engineVoice_ != hal::kInvalidVoice) audio_->stop(engineVoice_);
  audio_ = au;
  engineVoice_ = hal::kInvalidVoice;
  if (sampleRate >= 8000 && sampleRate <= 192000) audioRate_ = sampleRate;
  if (channels == 1 || channels == 2) audioCh_ = channels;
  chimePcm_ = audio::makeChime(audioRate_, audioCh_);
  blipPcm_ = audio::makeBlip(audioRate_, audioCh_);
  enginePcm_ = audio::makeEngineLoop(audioRate_, audioCh_);
}

void Game::playOneShot(const std::vector<std::int16_t>& pcm) {
  if (!audio_ || pcm.empty()) return;
  hal::PlayParams p;
  audio_->playPcm(pcm, p);
}

void Game::updateEngineSound() {
  if (!audio_) return;
  const int idx = player_.vehicleIndex();
  const bool driving = player_.mode() == PlayerMode::Vehicle && idx >= 0 &&
                       idx < static_cast<int>(vehicles_.size());
  if (driving && engineVoice_ == hal::kInvalidVoice && !enginePcm_.empty()) {
    hal::PlayParams p;
    p.loop = true;
    p.volume = 0.35f;
    engineVoice_ = audio_->playPcm(enginePcm_, p);
  } else if (!driving && engineVoice_ != hal::kInvalidVoice) {
    audio_->stop(engineVoice_);
    engineVoice_ = hal::kInvalidVoice;
  }
  if (driving && engineVoice_ != hal::kInvalidVoice) {
    const float spd = std::fabs(vehicles_[static_cast<std::size_t>(idx)].speed());
    audio_->setVoiceParams(engineVoice_, 0.35f, 0.7f + spd * 0.03f);
  }
}

void Game::shutdown() {
  if (audio_) {
    if (engineVoice_ != hal::kInvalidVoice) audio_->stop(engineVoice_);
    engineVoice_ = hal::kInvalidVoice;
    audio_->stopAll();
  }
  hud_.release(renderer_);
  renderer_.shutdown();
  ready_ = false;
}

gfx::DrawStats Game::drawStats() const { return renderer_.stats(); }

void Game::resize(std::uint32_t width, std::uint32_t height) {
  if (!ready_ || width == 0 || height == 0) return;
  screenW_ = width;
  screenH_ = height;
  renderer_.resize(width, height);
  camera_.setPerspective(65.0f, width / static_cast<float>(height), 0.3f, 1500.0f);
  sizeHud(width, height);
}

void Game::sizeHud(std::uint32_t width, std::uint32_t height) {
  // Lienzo HUD con el MISMO aspecto que la pantalla (sin estirar): 540p en
  // pantallas grandes, 270p en pequeñas. La subida va a 15 Hz (ver render()).
  const std::uint32_t ch = height >= 500 ? 540 : 270;
  std::uint32_t cw = static_cast<std::uint32_t>(ch * width / static_cast<float>(height) + 0.5f);
  if (cw < 320) cw = 320;
  if (cw > 1280) cw = 1280;
  hud_.release(renderer_);
  hud_.resize(cw, ch);
}

void Game::buildSampleContent() {
  // Calles garantizadas: los edificios ocupan como máximo el centro de
  // parcela ±(4 jitter + 13.2 medio lado), así que las líneas x/z en
  // k*42.67 (tercios de sector) tienen una banda libre de ~8 m en TODOS
  // los sectores. Spawns, parking, tráfico y objetivos van sobre calles.
  constexpr float kSt0 = 128.0f / 3.0f;        // 42.67
  constexpr float kSt1 = 2.0f * 128.0f / 3.0f;  // 85.33

  // Vehículos aparcados sobre la calle x=kSt1.
  phys::Vehicle v1, v2;
  v1.teleport({kSt1, 0, 100}, 0.0f);
  v2.teleport({kSt1, 0, 112}, 0.0f);
  vehicles_.push_back(v1);
  vehicles_.push_back(v2);

  // Tráfico en loop por calles (mismo sentido, lados opuestos).
  using math::Vec3f;
  traffic_.addCar({kSt0, 0, 128 + kSt0}, 0.0f,
                  {Vec3f{kSt0, 0, 256 + kSt0}, Vec3f{128 + kSt0, 0, 256 + kSt0},
                   Vec3f{128 + kSt0, 0, 128 + kSt0}, Vec3f{kSt0, 0, 128 + kSt0}},
                  6.0f);
  traffic_.addCar({128 + kSt0, 0, 256 + kSt0}, math::kPi,
                  {Vec3f{128 + kSt0, 0, 128 + kSt0}, Vec3f{kSt0, 0, 128 + kSt0},
                   Vec3f{kSt0, 0, 256 + kSt0}, Vec3f{128 + kSt0, 0, 256 + kSt0}},
                  6.0f);

  // Peatones ambiente sobre la calle x=kSt0.
  for (int i = 0; i < 6; ++i) {
    actors::Ped p(500u + static_cast<std::uint64_t>(i));
    p.spawn({kSt0, 2.0f, 60.0f + i * 15.0f}, 1.8f);
    p.wander();
    peds_.push_back(std::move(p));
  }

  // Misión 1: paseo con checkpoints (todo sobre calles).
  Mission tour;
  tour.name = "paseo";
  tour.reward = 100;
  tour.objectives = {
      {ObjectiveType::Reach, {kSt1, 0, 64}, 6.0f, 0.0f, "Ve a la avenida"},
      {ObjectiveType::Reach, {kSt0, 0, 64}, 6.0f, 0.0f, "Cruza al oeste"},
      {ObjectiveType::Reach, {kSt1, 0, 100}, 6.0f, 0.0f, "Vuelve al inicio"},
  };
  missions_.add(std::move(tour));

  // Misión 2: conductor (destino en intersección calle/borde).
  Mission driver;
  driver.name = "recadero";
  driver.reward = 250;
  driver.objectives = {
      {ObjectiveType::EnterVehicle, {}, 0, 0, "Sube a un coche"},
      {ObjectiveType::TimedReach,
       {128 + kSt0, 0, 256},
       8.0f,
       90.0f,
       "Llega al puerto en 90 s"},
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
  lastPad_ = pad;  // el HUD dibuja stick/botones con el mando real
  render();
  if (audio_) {
    const math::Vec3f pp = player_.pos();
    audio_->setListener(pp, {std::sin(camHeading_), 0.0f, std::cos(camHeading_)}, {0, 1, 0});
    audio_->update();
  }
}

void Game::stepFixed(const hal::PadState& pad) {
  // Cámara seguidora (tercera persona). Arrastrar-derecha = mirar-derecha
  // (el heading crece hacia la izquierda de pantalla, se resta).
  // Arrastrar-arriba (rightY<0) = subir la cámara.
  camHeading_ -= pad.rightX * 2.5f * phys::kFixedDt;
  camElev_ = math::clampf(camElev_ - pad.rightY * 8.0f * phys::kFixedDt, 2.0f, 10.0f);
  const math::Vec3f pp = player_.pos();
  const math::Vec3f behind{pp.x - std::sin(camHeading_) * 9.0f, pp.y + camElev_,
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
  updateEngineSound();
  (void)lastReward_;
}

void Game::render() {
  if (!ready_) return;
  gfx::FrameParams fp;
  fp.camera = camera_;
  fp.clearColor = {dayNight_.state().skyBottom.x, dayNight_.state().skyBottom.y,
                   dayNight_.state().skyBottom.z, 1.0f};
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
    renderer_.drawMesh(boxMesh_, playerMat_, m, 2.0f);
  }
  // Vehículos.
  for (std::size_t i = 0; i < vehicles_.size(); ++i) {
    const auto& v = vehicles_[i];
    const math::Mat4f m = math::Mat4f::translation(v.pos()) *
                          math::Mat4f::rotationY(v.heading()) *
                          math::Mat4f::scaling({2.0f, 1.3f, 4.2f});
    renderer_.drawMesh(boxMesh_, carMats_[i % 6], m, 4.0f);
  }
  // Tráfico.
  for (std::size_t i = 0; i < traffic_.count(); ++i) {
    const auto& c = traffic_.car(i).car;
    const math::Mat4f m = math::Mat4f::translation(c.pos()) *
                          math::Mat4f::rotationY(c.heading()) *
                          math::Mat4f::scaling({2.0f, 1.3f, 4.2f});
    renderer_.drawMesh(boxMesh_, carMats_[(i + 3) % 6], m, 4.0f);
  }
  // Peatones + polis.
  for (std::size_t i = 0; i < peds_.size(); ++i) {
    const math::Vec3f p = peds_[i].pos();
    const math::Mat4f m = math::Mat4f::translation({p.x, p.y - 0.9f, p.z}) *
                          math::Mat4f::scaling({0.8f, 1.8f, 0.8f});
    renderer_.drawMesh(boxMesh_, pedMats_[i % 4], m, 2.0f);
  }
  for (std::size_t i = 0; i < wanted_.activeCops(); ++i) {
    const math::Vec3f p = wanted_.cop(i).pos();
    const math::Mat4f m = math::Mat4f::translation({p.x, p.y - 0.9f, p.z}) *
                          math::Mat4f::scaling({0.8f, 1.8f, 0.8f});
    renderer_.drawMesh(boxMesh_, copMat_, m, 2.0f);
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
      // Minimapa según el layout compartido (debajo de los textos, sin tapar).
      const ui::TouchLayout ml(static_cast<float>(hud_.canvasW()),
                               static_cast<float>(hud_.canvasH()));
      const ui::TouchCircle mm = ml.minimap();
      hud_.drawMinimap(static_cast<int>(mm.cx + 0.5f), static_cast<int>(mm.cy + 0.5f),
                       static_cast<int>(mm.r + 0.5f), camHeading_, dots);
    }
    hud_.drawTouchControls(lastPad_, player_.mode() == PlayerMode::Vehicle);
  }
  hud_.render(renderer_, screenW_, screenH_);
  renderer_.endFrame();
  ++stats_.frames;
}

}  // namespace game
}  // namespace gta67
