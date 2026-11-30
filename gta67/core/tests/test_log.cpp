#include "mini_test.h"

#include "gta67/core/log.h"

TEST(Log, SinkLevelAndErrors) {
  int calls = 0;
  gta67::Level last = gta67::Level::Info;
  std::string lastMsg;
  gta67::setLogSink([&](gta67::Level l, const std::string& m) {
    ++calls;
    last = l;
    lastMsg = m;
  });
  gta67::setLogLevel(gta67::Level::Warn);
  GTA67_LOG_INFO("invisible %d", 1);
  EXPECT_EQ(calls, 0);
  GTA67_LOG_ERROR("visible %s", "x");
  EXPECT_EQ(calls, 1);
  EXPECT_TRUE(last == gta67::Level::Error);
  EXPECT_TRUE(lastMsg.find("visible x") != std::string::npos);
  gta67::setLogSink(nullptr);
  gta67::setLogLevel(gta67::Level::Info);

  EXPECT_FALSE(gta67::hasLastError());
  gta67::setLastError(gta67::kErrCore + 5, "boom");
  EXPECT_TRUE(gta67::hasLastError());
  EXPECT_EQ(gta67::getLastError().code, gta67::kErrCore + 5);
  gta67::clearLastError();
  EXPECT_FALSE(gta67::hasLastError());
}
