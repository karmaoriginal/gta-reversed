// Bucle principal Android (native_app_glue): ciclo de vida + core GTA67.
// EGL/GLES3 real se inicializa en F4; este esqueleto gestiona ventana, pausa,
// input y el update del núcleo.

#ifndef __ANDROID__
#error "android_main.cpp solo compila en Android (NDK)"
#endif

#include <android_native_app_glue.h>

#include <memory>

#include "gta67/core/clock.h"
#include "gta67/core/config.h"
#include "gta67/core/event.h"
#include "gta67/core/log.h"
#include "gta67/core/module.h"
#include "gta67/platform/android/android_clock.h"
#include "gta67/platform/android/android_fs.h"
#include "gta67/platform/android/android_log.h"
#include "gta67/platform/android/touch_input.h"

namespace {

struct App {
  gta67::EventBus events;
  gta67::Config config;
  gta67::ModuleRegistry modules;
  gta67::GameClock clock;
  std::unique_ptr<gta67::platform::AndroidFileSystem> fs;
  std::unique_ptr<gta67::platform::TouchInput> input;
  gta67::platform::AndroidClock sysClock;
  bool windowReady = false;
  bool running = true;
};

void onAppCmd(android_app* app, int32_t cmd) {
  auto* g = static_cast<App*>(app->userData);
  switch (cmd) {
    case APP_CMD_INIT_WINDOW:
      g->windowReady = true;
      GTA67_LOG_INFO("android: window init %dx%d (EGL en F4)", ANativeWindow_getWidth(app->window),
                     ANativeWindow_getHeight(app->window));
      g->input->setScreenSize(static_cast<float>(ANativeWindow_getWidth(app->window)),
                              static_cast<float>(ANativeWindow_getHeight(app->window)));
      break;
    case APP_CMD_TERM_WINDOW:
      g->windowReady = false;
      GTA67_LOG_INFO("android: window term");
      break;
    case APP_CMD_PAUSE:
      g->clock.setPaused(true);
      GTA67_LOG_INFO("android: pause");
      break;
    case APP_CMD_RESUME:
      g->clock.setPaused(false);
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
  GTA67_LOG_INFO("gta67 android skeleton boot");

  App g;
  app->userData = &g;
  app->onAppCmd = onAppCmd;
  app->onInputEvent = onInputEvent;

  g.fs = std::make_unique<gta67::platform::AndroidFileSystem>(
      app->activity->assetManager, app->activity->internalDataPath
                                            ? app->activity->internalDataPath
                                            : "/data/local/tmp");
  g.input = std::make_unique<gta67::platform::TouchInput>();

  gta67::ModuleContext ctx{&g.events, &g.config};
  if (!g.modules.initAll(ctx)) {
    GTA67_LOG_ERROR("android: module init failed");
    return;
  }
  g.clock.start(static_cast<double>(g.sysClock.nowNanos()) / 1e9);

  int events = 0;
  android_poll_source* source = nullptr;
  while (g.running) {
    while (ALooper_pollOnce(g.windowReady ? 0 : -1, nullptr, &events,
                            reinterpret_cast<void**>(&source)) >= 0) {
      if (source) source->process(app, source);
      if (app->destroyRequested) {
        g.running = false;
        break;
      }
    }
    if (!g.running || !g.windowReady) continue;
    const double now = static_cast<double>(g.sysClock.nowNanos()) / 1e9;
    g.clock.frame(now);
    const int steps = g.clock.consumeSteps();
    for (int i = 0; i < steps; ++i) {
      g.modules.updateAll(gta67::GameClock::kFixedStepSec);
    }
    g.events.dispatch();
    // Render (F4) y present van aquí.
  }

  g.modules.shutdownAll();
  GTA67_LOG_INFO("android: shutdown");
}
