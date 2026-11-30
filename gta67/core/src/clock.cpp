#include "gta67/core/clock.h"

namespace gta67 {

void GameClock::start(double nowSec) {
  last_ = nowSec;
  acc_ = 0.0;
  sim_time_ = 0.0;
  frames_ = 0;
  fps_ = 0.0;
  started_ = true;
}

void GameClock::frame(double nowSec) {
  if (!started_) {
    start(nowSec);
    return;
  }
  double dt = nowSec - last_;
  last_ = nowSec;
  if (dt < 0.0) dt = 0.0;
  if (dt > kMaxFrameSec) dt = kMaxFrameSec;
  ++frames_;
  if (dt > 0.0) {
    const double inst = 1.0 / dt;
    fps_ = frames_ == 1 ? inst : fps_ * 0.95 + inst * 0.05;
  }
  if (!paused_) acc_ += dt * time_scale_;
}

int GameClock::consumeSteps(int maxSteps) {
  if (maxSteps < 0) maxSteps = 0;
  int n = 0;
  // Épsilon: múltiplos exactos del paso deben consumirse pese al redondeo FP.
  constexpr double kEps = 1e-9;
  while (acc_ + kEps >= kFixedStepSec && n < maxSteps) {
    acc_ -= kFixedStepSec;
    if (acc_ < 0.0) acc_ = 0.0;
    sim_time_ += kFixedStepSec;
    ++n;
  }
  if (n == maxSteps) acc_ = 0.0;  // descarta backlog (evita espiral)
  return n;
}

}  // namespace gta67
