#include "gta67/game/mission.h"

#include <cmath>

namespace gta67 {
namespace game {

MissionManager::MissionManager(EventBus* bus) : bus_(bus) {}

void MissionManager::add(Mission m) { missions_[m.name] = std::move(m); }

bool MissionManager::start(const std::string& name) {
  if (state_ == MissionState::Active) return false;
  if (!missions_.count(name)) return false;
  active_ = name;
  objIdx_ = 0;
  objTime_ = 0.0f;
  missionTime_ = 0.0f;
  state_ = MissionState::Active;
  return true;
}

void MissionManager::abort() {
  if (state_ != MissionState::Active) return;
  state_ = MissionState::Failed;
  if (bus_) {
    bus_->enqueue(MissionFailed{active_});
    bus_->dispatch();
  }
}

const Objective* MissionManager::currentObjective() const {
  if (state_ != MissionState::Active) return nullptr;
  const Mission& m = missions_.at(active_);
  if (objIdx_ < 0 || objIdx_ >= static_cast<int>(m.objectives.size())) return nullptr;
  return &m.objectives[static_cast<std::size_t>(objIdx_)];
}

void MissionManager::update(float dt, const MissionCtx& ctx) {
  if (state_ != MissionState::Active || dt <= 0) return;
  const Mission& m = missions_.at(active_);
  missionTime_ += dt;
  if (m.timeLimit > 0 && missionTime_ > m.timeLimit) {
    state_ = MissionState::Failed;
    if (bus_) {
      bus_->enqueue(MissionFailed{active_});
      bus_->dispatch();
    }
    return;
  }
  if (objIdx_ >= static_cast<int>(m.objectives.size())) return;  // sin objetivos
  const Objective& o = m.objectives[static_cast<std::size_t>(objIdx_)];
  objTime_ += dt;
  bool done = false, failed = false;
  switch (o.type) {
    case ObjectiveType::Reach: {
      const float dx = ctx.playerPos.x - o.pos.x, dz = ctx.playerPos.z - o.pos.z;
      done = (dx * dx + dz * dz) <= o.radius * o.radius;
      break;
    }
    case ObjectiveType::EnterVehicle:
      done = ctx.inVehicle;
      break;
    case ObjectiveType::ExitVehicle:
      done = !ctx.inVehicle;
      break;
    case ObjectiveType::TimedReach: {
      const float dx = ctx.playerPos.x - o.pos.x, dz = ctx.playerPos.z - o.pos.z;
      if ((dx * dx + dz * dz) <= o.radius * o.radius)
        done = true;
      else if (objTime_ > o.seconds)
        failed = true;
      break;
    }
    case ObjectiveType::LoseWanted:
      done = ctx.wanted == 0;
      break;
    case ObjectiveType::Survive:
      done = objTime_ >= o.seconds;
      break;
  }
  if (failed) {
    state_ = MissionState::Failed;
    if (bus_) {
      bus_->enqueue(MissionFailed{active_});
      bus_->dispatch();
    }
    return;
  }
  if (!done) return;
  if (bus_) bus_->enqueue(ObjectiveComplete{active_, objIdx_});
  ++objIdx_;
  objTime_ = 0.0f;
  if (objIdx_ >= static_cast<int>(m.objectives.size())) {
    state_ = MissionState::Passed;
    ++completed_;
    if (bus_) bus_->enqueue(MissionPassed{active_, m.reward});
  }
  if (bus_) bus_->dispatch();
}

}  // namespace game
}  // namespace gta67
