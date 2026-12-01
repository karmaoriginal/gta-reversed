// Demo headless F11: juega guionizado por calles (a pie -> coche ->
// misión "recadero" -> baja) y verifica el resultado end-to-end.
// Sale 0 solo si todo cuadra (ctest: demo_headless).

#include <cmath>
#include <cstdio>
#include <vector>

#include "gta67/core/log.h"
#include "gta67/game/game.h"
#include "gta67/platform/host/file_audio.h"
#include "gta67/platform/host/host_fs.h"
#include "gta67/platform/host/null_graphics.h"

#ifndef GTA67_DEMO_ASSETS
#error "GTA67_DEMO_ASSETS no definido"
#endif

namespace {

constexpr float kSt1 = 2.0f * 128.0f / 3.0f;  // 85.33 (calle N-S)
constexpr float kDx = 128.0f + 128.0f / 3.0f;  // 170.67 (destino E)

float wrapAngle(float a) {
  while (a > gta67::math::kPi) a -= 2.0f * gta67::math::kPi;
  while (a < -gta67::math::kPi) a += 2.0f * gta67::math::kPi;
  return a;
}

float distXZ(const gta67::math::Vec3f& a, const gta67::math::Vec3f& b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return std::sqrt(dx * dx + dz * dz);
}

// Stick a pie hacia `target` (relativo a cámara).
gta67::hal::PadState steerFoot(const gta67::math::Vec3f& from,
                               const gta67::math::Vec3f& target, float camH) {
  gta67::hal::PadState pad;
  const float dx = target.x - from.x, dz = target.z - from.z;
  const float d = std::sqrt(dx * dx + dz * dz);
  if (d < 0.5f) return pad;
  const float fx = std::sin(camH), fz = std::cos(camH);
  pad.leftX = (dx / d) * -fz + (dz / d) * fx;  // derecha = (-fz, +fx)
  pad.leftY = -((dx / d) * fx + (dz / d) * fz);
  pad.sprint = d > 8.0f;
  return pad;
}

}  // namespace

int main() {
  gta67::platform::HostFileSystem fs(GTA67_DEMO_ASSETS, GTA67_DEMO_ASSETS);
  gta67::platform::NullGraphics null;
  gta67::platform::FileAudio audio;
  if (!audio.init({22050, 2})) {
    std::printf("DEMO FAIL: audio init\n");
    return 1;
  }
  gta67::game::Game game(&fs, &null);
  game.setAudioBackend(&audio, 22050, 2);
  std::string err;
  if (!game.init(1280, 720, &err)) {
    std::printf("DEMO FAIL: init: %s\n", err.c_str());
    return 1;
  }
  if (!game.missions().start("recadero")) {
    std::printf("DEMO FAIL: no mission\n");
    return 1;
  }

  const gta67::math::Vec3f carPos{kSt1, 0, 100};
  const std::vector<gta67::math::Vec3f> route = {
      {kSt1, 0, 200}, {kSt1, 0, 256}, {kDx, 0, 256}};
  std::size_t wp = 0;
  bool wasInVehicle = false, exited = false, done = false;
  float odoCar = 0.0f;  // metros recorridos en coche
  gta67::math::Vec3f prevPos{0, 0, 0};
  bool havePrev = false;
  bool enterHeld = false;

  constexpr int kFrames = 1200;  // 20 s máx, con salida anticipada
  for (int f = 0; f < kFrames && !done; ++f) {
    gta67::hal::PadState pad;
    const auto ppos = game.player().pos();
    const bool inCar = game.player().mode() == gta67::game::PlayerMode::Vehicle;
    if (inCar) wasInVehicle = true;

    if (!inCar && !exited) {
      if (distXZ(ppos, carPos) < 3.0f) {
        pad.enterExit = !enterHeld;
        enterHeld = true;
      } else {
        pad = steerFoot(ppos, carPos, game.camHeading());
      }
    } else if (inCar && game.missions().objectiveIndex() == 1) {
      // Conduce la ruta; frena en esquinas cerradas.
      while (wp < route.size() && distXZ(ppos, route[wp]) < 8.0f) ++wp;
      if (wp >= route.size()) wp = route.size() - 1;
      const auto tgt = route[wp];
      const float dx = tgt.x - ppos.x, dz = tgt.z - ppos.z;
      const float d = std::sqrt(dx * dx + dz * dz);
      const float diff = wrapAngle(std::atan2(dx, dz) - game.player().heading());
      pad.leftX = gta67::math::clampf(-diff * 1.8f, -1.0f, 1.0f);  // steer>0 = izq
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
        pad.leftY = 0.5f;  // destino final: frena encima
    } else if (inCar) {
      pad.leftY = 0.5f;
      if (f > 60) {
        pad = gta67::hal::PadState{};
        pad.enterExit = !enterHeld;
        enterHeld = true;
        if (game.missions().state() == gta67::game::MissionState::Passed) exited = true;
      }
    } else {
      pad = steerFoot(ppos, {kDx + 10, 0, 256}, game.camHeading());
      if (game.stats().playtime > 2.0f && exited) done = f > 900;
    }
    if (!pad.enterExit) enterHeld = false;

    game.frame(1.0f / 60.0f, pad);
    if (inCar && havePrev) odoCar += distXZ(game.player().pos(), prevPos);
    prevPos = game.player().pos();
    havePrev = true;
    if ((f + 1) % 120 == 0) {
      const auto ds = game.drawStats();
      std::printf("t=%5.1fs %-7s pos=(%6.1f,%6.1f) obj=%d wp=%zu draws=%u $%d\n",
                  game.stats().playtime, inCar ? "COCHE" : "A PIE", ppos.x, ppos.z,
                  game.missions().objectiveIndex(), wp, ds.draws, game.stats().money);
    }
  }

  const bool passed = game.missions().state() == gta67::game::MissionState::Passed;
  const bool clean = !gta67::hasLastError();
  std::string wavErr;
  const bool wavOk = audio.saveWav("gta67_demo.wav", &wavErr);
  std::printf("frames=%llu steps=%llu money=%d passed=%d wasInCar=%d odo=%.0fm clean=%d\n",
              (unsigned long long)game.stats().frames, (unsigned long long)game.stats().simSteps,
              game.stats().money, (int)passed, (int)wasInVehicle, odoCar, (int)clean);
  std::printf("audio: %zu frames -> gta67_demo.wav (%s)\n", audio.renderedFrames(),
              wavOk ? "ok" : wavErr.c_str());
  game.shutdown();

  bool ok = true;
  auto check = [&](bool c, const char* m) {
    if (!c) {
      std::printf("DEMO FAIL: %s\n", m);
      ok = false;
    }
  };
  check(game.stats().frames > 100u, "pocos frames");
  check(wasInVehicle, "nunca subio al coche");
  check(odoCar > 200.0f, "no condujo la ruta");
  check(passed, "mision recadero no superada");
  check(game.stats().money == 250, "recompensa incorrecta");
  check(wavOk, "no se pudo guardar gta67_demo.wav");
  check(audio.renderedFrames() > 0u, "audio sin frames");
  check(clean, "hubo errores (lastError)");
  if (ok) std::printf("DEMO OK\n");
  return ok ? 0 : 1;
}
