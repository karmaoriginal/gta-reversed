// Bucle principal Android (native_app_glue): Game + GLES3 + táctil.
// F11: integra el juego completo. Requiere NDK (sin chequeo en host).

#ifndef __ANDROID__
#error "android_main.cpp solo compila en Android (NDK)"
#endif

#include <android_native_app_glue.h>

#include <memory>
#include <string>

#include "gta67/core/log.h"
#include "gta67/game/game.h"
#include "gta67/platform/android/aaudio_device.h"
#include "gta67/platform/android/android_clock.h"
#include "gta67/platform/android/android_fs.h"
#include "gta67/platform/android/android_log.h"
#include "gta67/platform/android/gles_device.h"
#include "gta67/platform/android/touch_input.h"

namespace {

struct App {
  std::unique_ptr<gta67::platform::AndroidFileSystem> fs;
  std::unique_ptr<gta67::platform::TouchInput> input;
  std::unique_ptr<gta67::platform::GlesDevice> gfx;
  std::unique_ptr<gta67::platform::AaudioDevice> audio;
  std::unique_ptr<gta67::game::Game> game;
  gta67::platform::AndroidClock sysClock;
  bool windowReady = false;
  bool paused = false;
  bool running = true;
  double lastTime = 0.0;
};

void onAppCmd(android_app* app, int32_t cmd) {
  auto* g = static_cast<App*>(app->userData);
  switch (cmd) {
    case APP_CMD_INIT_WINDOW: {
      const auto w = static_cast<std::uint32_t>(ANativeWindow_getWidth(app->window));
      const auto h = static_cast<std::uint32_t>(ANativeWindow_getHeight(app->window));
      GTA67_LOG_INFO("android: window %ux%u", w, h);
      g->gfx->setWindow(app->window);
      g->input->setScreenSize(static_cast<float>(w), static_cast<float>(h));
      if (!g->game->ready()) {
        std::string err;
        if (!g->game->init(w, h, &err)) {
          GTA67_LOG_ERROR("android: game init failed: %s", err.c_str());
          g->running = false;
          break;
        }
        g->game->missions().start("paseo");  // auto-arranque experimental
        // Audio: el synth de Game usa el formato concedido por AAudio.
        // Si falla, el juego sigue en silencio (audio_ nulo).
        if (g->audio->init({44100, 2})) {
          g->game->setAudioBackend(g->audio.get(), g->audio->actualRate(),
                                   g->audio->actualChannels());
        } else {
          GTA67_LOG_ERROR("android: audio init failed, silent mode");
        }
      } else {
        g->game->resize(w, h);
      }
      g->lastTime = static_cast<double>(g->sysClock.nowNanos()) / 1e9;
      g->windowReady = true;
      break;
    }
    case APP_CMD_TERM_WINDOW:
      g->windowReady = false;
      g->gfx->setWindow(nullptr);
      GTA67_LOG_INFO("android: window term");
      break;
    case APP_CMD_PAUSE:
      g->paused = true;
      GTA67_LOG_INFO("android: pause");
      break;
    case APP_CMD_RESUME:
      g->paused = false;
      g->lastTime = static_cast<double>(g->sysClock.nowNanos()) / 1e9;
      GTA67_LOG_INFO("android: resume");
      break;
    case APP_CMD_DESTROY:
      g->running = false;
      break;
    default:
      break;
  }
}

int32_t onInputEvent(android_app* app, AInputEvent* event) {
  auto* g = static_cast<App*>(app->userData);
  if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) return 0;
  const int32_t action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
  const std::size_t n = AMotionEvent_getPointerCount(event);
  for (std::size_t i = 0; i < n; ++i) {
    const int32_t id = AMotionEvent_getPointerId(event, i);
    const float x = AMotionEvent_getX(event, i);
    const float y = AMotionEvent_getY(event, i);
    using TI = gta67::platform::TouchInput;
    TI::Action a = TI::Move;
    if (action == AMOTION_EVENT_ACTION_DOWN || action == AMOTION_EVENT_ACTION_POINTER_DOWN)
      a = TI::Down;
    else if (action == AMOTION_EVENT_ACTION_UP ||
             action == AMOTION_EVENT_ACTION_POINTER_UP ||
             action == AMOTION_EVENT_ACTION_CANCEL)
      a = TI::Up;
    g->input->feedTouch(a, id, x, y);
  }
  return 1;
}

}  // namespace

void android_main(android_app* app) {
  gta67::setLogSink([](gta67::Level lvl, const std::string& msg) {
    gta67::platform::AndroidLog().write(static_cast<int>(lvl), msg);
  });
  GTA67_LOG_INFO("gta67 android boot (F11)");

  App g;
  app->userData = &g;
  app->onAppCmd = onAppCmd;
  app->onInputEvent = onInputEvent;

  g.fs = std::make_unique<gta67::platform::AndroidFileSystem>(
      app->activity->assetManager, app->activity->internalDataPath
                                       ? app->activity->internalDataPath
                                       : "/data/local/tmp");
  g.input = std::make_unique<gta67::platform::TouchInput>();
  g.gfx = std::make_unique<gta67::platform::GlesDevice>();
  g.audio = std::make_unique<gta67::platform::AaudioDevice>();
  g.game = std::make_unique<gta67::game::Game>(g.fs.get(), g.gfx.get());

  int events = 0;
  android_poll_source* source = nullptr;
  std::uint64_t frame = 0;
  while (g.running) {
    while (ALooper_pollOnce(g.windowReady && !g.paused ? 0 : -1, nullptr, &events,
                            reinterpret_cast<void**>(&source)) >= 0) {
      if (source) source->process(app, source);
      if (app->destroyRequested) {
        g.running = false;
        break;
      }
    }
    if (!g.running || !g.windowReady || g.paused || !g.game->ready()) continue;
    const double now = static_cast<double>(g.sysClock.nowNanos()) / 1e9;
    float dt = static_cast<float>(now - g.lastTime);
    g.lastTime = now;
    if (dt < 0) dt = 0;
    gta67::hal::PadState pad, pad2;
    gta67::hal::SystemKeys sys;
    g.input->setInVehicle(g.game->player().mode() == gta67::game::PlayerMode::Vehicle);
    g.input->poll(pad, pad2, sys);
    g.game->frame(dt, pad);
    if (++frame % 300 == 0) {
      const auto ds = g.game->drawStats();
      GTA67_LOG_INFO("android: frame %llu t=%.1fs money=%d wanted=%d draws=%u culled=%u", frame,
                     g.game->stats().playtime, g.game->stats().money,
                     g.game->wanted().level(), ds.draws, ds.culled);
    }
  }

  g.game->shutdown();
  GTA67_LOG_INFO("android: shutdown");
}
