#pragma once

// Registro de errores y logging portable (estilo printf, sin <format>).
// La plataforma redirige el sink (stderr por defecto; logcat en Android).

#include <functional>
#include <string>

namespace gta67 {

enum class Level { Trace = 0, Debug, Info, Warn, Error, Fatal };

using LogSink = std::function<void(Level, const std::string&)>;

void setLogSink(LogSink sink);  // nullptr => vuelve a stderr
void setLogLevel(Level level);
Level getLogLevel();
const char* levelName(Level level);

void log(Level level, const char* file, int line, const char* fmt, ...);

#define GTA67_LOG_TRACE(...) ::gta67::log(::gta67::Level::Trace, __FILE__, __LINE__, __VA_ARGS__)
#define GTA67_LOG_DEBUG(...) ::gta67::log(::gta67::Level::Debug, __FILE__, __LINE__, __VA_ARGS__)
#define GTA67_LOG_INFO(...) ::gta67::log(::gta67::Level::Info, __FILE__, __LINE__, __VA_ARGS__)
#define GTA67_LOG_WARN(...) ::gta67::log(::gta67::Level::Warn, __FILE__, __LINE__, __VA_ARGS__)
#define GTA67_LOG_ERROR(...) ::gta67::log(::gta67::Level::Error, __FILE__, __LINE__, __VA_ARGS__)
#define GTA67_LOG_FATAL(...) ::gta67::log(::gta67::Level::Fatal, __FILE__, __LINE__, __VA_ARGS__)

// Registro de último error (thread-local): códigos estables por subsistema.
struct ErrorInfo {
  int code = 0;
  std::string message;
};

void setLastError(int code, const std::string& message);
bool hasLastError();
ErrorInfo getLastError();
void clearLastError();

// Códigos base por subsistema (rango reservado de 1000).
constexpr int kErrCore = 1000;
constexpr int kErrResource = 2000;
constexpr int kErrGraphics = 3000;
constexpr int kErrWorld = 4000;
constexpr int kErrPhysics = 5000;
constexpr int kErrAI = 6000;
constexpr int kErrMission = 7000;
constexpr int kErrUI = 8000;
constexpr int kErrPlatform = 9000;
constexpr int kErrAudio = 10000;

}  // namespace gta67
