#include "mini_test.h"

#include "gta67/core/event.h"

namespace {
struct EvA {
  int v = 0;
};
struct EvB {
  int v = 0;
};
}  // namespace

TEST(Event, ImmediateAndUnsubscribe) {
  gta67::EventBus bus;
  int sum = 0;
  auto id1 = bus.subscribe<EvA>([&](const EvA& e) { sum += e.v; });
  auto id2 = bus.subscribe<EvA>([&](const EvA& e) { sum += e.v * 10; });
  bus.emit(EvA{2});
  EXPECT_EQ(sum, 22);
  bus.unsubscribe(id1);
  bus.emit(EvA{1});
  EXPECT_EQ(sum, 32);
  (void)id2;
  // Otro tipo no interfiere.
  bus.subscribe<EvB>([&](const EvB&) { sum += 1000; });
  bus.emit(EvA{0});
  EXPECT_EQ(sum, 32);
}

TEST(Event, QueuedDispatch) {
  gta67::EventBus bus;
  int n = 0;
  bus.subscribe<EvA>([&](const EvA&) { ++n; });
  bus.enqueue(EvA{});
  bus.enqueue(EvA{});
  EXPECT_EQ(bus.queuedCount(), 2u);
  EXPECT_EQ(n, 0);
  bus.dispatch();
  EXPECT_EQ(n, 2);
  EXPECT_EQ(bus.queuedCount(), 0u);
}
