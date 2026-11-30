#include "mini_test.h"

#include "gta67/core/clock.h"

TEST(Clock, FixedSteps) {
  gta67::GameClock c;
  c.start(0.0);
  c.frame(0.05);  // 50ms -> 2 pasos de 20ms + 10ms resto
  EXPECT_EQ(c.consumeSteps(), 2);
  EXPECT_FLOAT_EQ(c.simTime(), 0.04);
  EXPECT_FLOAT_EQ(c.accumulator(), 0.01);
  c.frame(0.06);  // +10ms -> completa otro paso
  EXPECT_EQ(c.consumeSteps(), 1);
  EXPECT_FLOAT_EQ(c.simTime(), 0.06);
  EXPECT_EQ(c.frameCount(), 2u);
}

TEST(Clock, PauseScaleAndBacklog) {
  gta67::GameClock c;
  c.start(0.0);
  c.setPaused(true);
  c.frame(1.0);
  EXPECT_EQ(c.consumeSteps(), 0);
  c.setPaused(false);
  c.setTimeScale(0.5);
  c.frame(1.04);  // 40ms * 0.5 = 20ms -> 1 paso
  EXPECT_EQ(c.consumeSteps(), 1);
  // Backlog gigante se descarta tras maxSteps.
  c.setTimeScale(1.0);
  c.frame(1.04 + 10.0);
  EXPECT_EQ(c.consumeSteps(5), 5);
  EXPECT_FLOAT_EQ(c.accumulator(), 0.0);
  EXPECT_GT(c.fps(), 0.0);
}
