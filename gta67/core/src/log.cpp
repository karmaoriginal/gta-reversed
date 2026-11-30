#include "gta67/core/log.h"

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <vector>

namespace gta67 {
namespace {

std::mutex g_mutex;
LogSink g_sink;  // vacío => stderr
Level g_level = Level::Info;

void defaultSink(Level level, const std::string& msg) {
  std::fprintf(stderr, "[%s] %s\n", levelName(level), msg.c_str());
}

}  // namespace

void setLogSink(LogSink sink) {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_sink = std::move(sink);
}

void setLogLevel(Level level) {
  std::lock_guard<std::mutex> lock(g_mutex);
  g_level = level;
}

Level getLogLevel() {
  std::lock_guard<std::mutex> lock(g_mutex);
  return g_level;
}

const char* levelName(Level level) {
  switch (level) {
    case Level::Trace: return "TRACE";
    case Level::Debug: return "DEBUG";
    case Level::Info: return "INFO";
    case Level::Warn: return "WARN";
    case Level::Error: return "ERROR";
    case Level::Fatal: return "FATAL";
  }
  return "?";
}

void log(Level level, const char* file, int line, const char* fmt, ...) {
  LogSink sink;
  Level minLevel;
  {
    std::lock_guard<std::mutex> lock(g_mutex);
    sink = g_sink;
    minLevel = g_level;
  }
  if (level < minLevel) return;

  char stack[1024];
  va_list ap;
  va_start(ap, fmt);
  va_list ap2;
  va_copy(ap2, ap);
  const int need = std::vsnprintf(stack, sizeof(stack), fmt, ap);
  va_end(ap);
  std::string body;
  if (need < 0) {
    body = "(log format error)";
  } else if (static_cast<size_t>(need) < sizeof(stack)) {
    body.assign(stack, static_cast<size_t>(need));
  } else {
    std::vector<char> buf(static_cast<size_t>(need) + 1);
    std::vsnprintf(buf.data(), buf.size(), fmt, ap2);
    body.assign(buf.data(), static_cast<size_t>(need));
  }
  va_end(ap2);

  char head[64];
  std::snprintf(head, sizeof(head), "%s:%d: ", file ? file : "?", line);
  const std::string full = std::string(head) + body;
  if (sink) {
    sink(level, full);
  } else {
    defaultSink(level, full);
  }
}

namespace {
thread_local ErrorInfo t_lastError;
thread_local bool t_hasError = false;
}  // namespace

void setLastError(int code, const std::string& message) {
  t_lastError.code = code;
  t_lastError.message = message;
  t_hasError = true;
}

bool hasLastError() { return t_hasError; }
ErrorInfo getLastError() { return t_lastError; }
void clearLastError() {
  t_lastError = ErrorInfo{};
  t_hasError = false;
}

}  // namespace gta67
