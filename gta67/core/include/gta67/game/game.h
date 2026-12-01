#pragma once

// Game: orquestador jugable. Une mundo, jugador, tráfico, peatones,
// búsqueda, misiones, día/noche y render en un bucle a paso fijo 50 Hz.
// Portable: solo usa el HAL + core (mismo código en host y Android).

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "gta67/actors/ped.h"
#include "gta67/actors/traffic.h"
#include "gta67/actors/wanted.h"
#include "gta67/core/event.h"
#include "gta67/game/mission.h"
#include "gta67/game/player.h"
#include "gta67/gfx/camera.h"
#include "gta67/gfx/lights.h"
#include "gta67/gfx/material.h"
#include "gta67/gfx/particles.h"
#include "gta67/gfx/renderer.h"
#include "gta67/hal/hal.h"
#include "gta67/phys/collide.h"
#include "gta67/res/formats.h"
#include "gta67/res/resources.h"
#include "gta67/res/streaming.h"
#include "gta67/ui/hud.h"
#include "gta67/world/world.h"

namespace gta67 {
namespace game {

struct GameStats {
  int money = 0;
  int missionsPassed = 0;
  float playtime = 0.0f;
  std::uint64_t frames = 0;
  std::uint64_t simSteps = 0;
};

class Game {
 public:
  Game(hal::IFileSystem* fs, hal::IGraphicsDevice* gfx);
  Game(const Game&) = delete;
  Game& operator=(const Game&) = delete;

  bool init(std::uint32_t width, std::uint32_t height, std::string* err = nullptr);
  void shutdown();
  void resize(std::uint32_t width, std::uint32_t height);  // rotación/recuperar ventana

  // Audio opcional (nulo por defecto): campana al superar misión, blip al
  // subir wanted y loop de motor con pitch según velocidad. rate/ch deben
  // coincidir con el spec del backend.
  void setAudioBackend(hal::IAudioBackend* au, std::uint32_t sampleRate = 22050,
                       std::uint16_t channels = 2);

  // Un frame: dt real (s) + mando; por dentro acumula pasos fijos 50 Hz.
  void frame(float dt, const hal::PadState& pad);
  void render();

  const GameStats& stats() const { return stats_; }
  const Player& player() const { return player_; }
  const MissionManager& missions() const { return missions_; }
  MissionManager& missions() { return missions_; }
  const actors::Wanted& wanted() const { return wanted_; }
  const gfx::Camera& camera() const { return camera_; }
  const ui::Hud& hud() const { return hud_; }
  float camHeading() const { return camHeading_; }
  gfx::DrawStats drawStats() const;
  bool ready() const { return ready_; }

 private:
  void stepFixed(const hal::PadState& pad);
  void sizeHud(std::uint32_t width, std::uint32_t height);
  void buildSampleContent();
  void playOneShot(const std::vector<std::int16_t>& pcm);
  void updateEngineSound();

  hal::IFileSystem* fs_ = nullptr;
  hal::IGraphicsDevice* gfx_ = nullptr;
  EventBus bus_;
  res::ResourceManager res_;
  res::StreamingManager sm_;
  world::World world_;
  Player player_;
  actors::TrafficManager traffic_;
  actors::Wanted wanted_;
  std::vector<actors::Ped> peds_;
  std::vector<phys::Vehicle> vehicles_;
  MissionManager missions_;
  gfx::DayNightCycle dayNight_;
  gfx::Camera camera_;
  gfx::Renderer renderer_;
  ui::Hud hud_;
  float lastHudDraw_ = -1.0f;  // throttle HUD a 15 Hz (F10)
  std::uint32_t screenW_ = 0, screenH_ = 0;
  gfx::Material solidMat_;
  gfx::Material playerMat_, copMat_;  // actor local + polis
  gfx::Material pedMats_[4];          // peatones variados
  gfx::Material carMats_[6];          // coches variados
  res::MeshData boxMesh_;
  float camHeading_ = 0.0f;
  float camElev_ = 4.5f;  // altura de cámara (stick derecho vertical)
  hal::PadState lastPad_;  // último mando (el HUD dibuja stick/botones)
  float accumulator_ = 0.0f;
  GameStats stats_;
  int lastReward_ = 0;
  hal::IAudioBackend* audio_ = nullptr;
  std::uint32_t audioRate_ = 22050;
  std::uint16_t audioCh_ = 2;
  std::vector<std::int16_t> chimePcm_, blipPcm_, enginePcm_;
  hal::VoiceId engineVoice_ = hal::kInvalidVoice;
  int lastWantedLevel_ = 0;
  bool ready_ = false;
};

}  // namespace game
}  // namespace gta67
