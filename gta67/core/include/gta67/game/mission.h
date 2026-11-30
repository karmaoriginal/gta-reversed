#pragma once

// Misiones: lista ordenada de objetivos + estado + eventos.
// Contexto mínimo (posición, vehículo, búsqueda) para testear sin Game.

#include <string>
#include <unordered_map>
#include <vector>

#include "gta67/core/event.h"
#include "gta67/math/vec.h"

namespace gta67 {
namespace game {

struct MissionCtx {
  math::Vec3f playerPos{0, 0, 0};
  bool inVehicle = false;
  float speed = 0.0f;
  int wanted = 0;
};

enum class ObjectiveType : std::uint8_t {
  Reach,         // llegar a pos (radio)
  EnterVehicle,  // subirse a un vehículo
  ExitVehicle,   // bajarse
  TimedReach,    // llegar antes de que acabe seconds
  LoseWanted,    // bajar búsqueda a 0
  Survive        // aguantar seconds
};

struct Objective {
  ObjectiveType type = ObjectiveType::Reach;
  math::Vec3f pos{0, 0, 0};
  float radius = 5.0f;
  float seconds = 0.0f;
  std::string text;  // descripción para el HUD
};

enum class MissionState : std::uint8_t { Inactive, Active, Passed, Failed };

struct ObjectiveComplete {
  std::string mission;
  int index = 0;
};
struct MissionPassed {
  std::string mission;
  int reward = 0;
};
struct MissionFailed {
  std::string mission;
};

struct Mission {
  std::string name;
  std::vector<Objective> objectives;
  int reward = 0;
  float timeLimit = 0.0f;  // 0 = sin límite
};

class MissionManager {
 public:
  explicit MissionManager(EventBus* bus);

  void add(Mission m);
  bool start(const std::string& name);  // false si hay otra activa o no existe
  void abort();                         // falla la activa
  void update(float dt, const MissionCtx& ctx);

  MissionState state() const { return state_; }
  const std::string& active() const { return active_; }
  int objectiveIndex() const { return objIdx_; }
  const Objective* currentObjective() const;
  int completedCount() const { return completed_; }

 private:
  EventBus* bus_ = nullptr;
  std::unordered_map<std::string, Mission> missions_;
  std::string active_;
  MissionState state_ = MissionState::Inactive;
  int objIdx_ = 0;
  float objTime_ = 0.0f;
  float missionTime_ = 0.0f;
  int completed_ = 0;
};

}  // namespace game
}  // namespace gta67
