#pragma once

// Reloj de juego: acumulador de paso fijo (50 Hz, como CTimer de referencia),
// escala de tiempo, pausa y estimación de FPS. Lógica pura (testeable con
// tiempos sintéticos); la plataforma aporta `now` en segundos.

#include <cstdint>

namespace gta67 {

class GameClock {
 public:
  static constexpr double kFixedStepSec = 1.0 / 50.0;
  static constexpr double kMaxFrameSec = 0.25;  // anti-espiral

  GameClock() = default;

  void start(double nowSec);
  // Avanza el reloj con el tiempo actual (segundos, monotónico).
  void frame(double nowSec);
  // Pasos fijos pendientes (avanza simTime). Descarta backlog tras maxSteps.
  int consumeSteps(int maxSteps = 5);

  double simTime() const { return sim_time_; }
  std::uint64_t frameCount() const { return frames_; }
  double fps() const { return fps_; }
  double accumulator() const { return acc_; }

  void setTimeScale(double s) { time_scale_ = s < 0.0 ? 0.0 : s; }
  double timeScale() const { return time_scale_; }
  void setPaused(bool p) { paused_ = p; }
  bool paused() const { return paused_; }

 private:
  double last_ = 0.0, acc_ = 0.0, sim_time_ = 0.0;
  double time_scale_ = 1.0, fps_ = 0.0;
  std::uint64_t frames_ = 0;
  bool started_ = false, paused_ = false;
};

}  // namespace gta67
