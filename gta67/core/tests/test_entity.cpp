#include "mini_test.h"

#include "gta67/core/entity.h"

namespace {
struct Health {
  int hp = 100;
};
struct Tag {
  int id = 0;
};
}  // namespace

TEST(Entity, CreateDestroyGenerations) {
  gta67::EntityManager em;
  auto a = em.create();
  auto b = em.create();
  EXPECT_NE(a, gta67::kInvalidEntity);
  EXPECT_NE(a, b);
  EXPECT_TRUE(em.alive(a));
  EXPECT_EQ(em.aliveCount(), 2u);
  em.add<Health>(a, Health{50});
  EXPECT_TRUE(em.has<Health>(a));
  EXPECT_EQ(em.get<Health>(a)->hp, 50);
  EXPECT_FALSE(em.has<Health>(b));
  em.destroy(a);
  EXPECT_FALSE(em.alive(a));  // ID viejo invalidado
  EXPECT_EQ(em.get<Health>(a), nullptr);
  EXPECT_EQ(em.aliveCount(), 1u);
  auto c = em.create();  // reutiliza índice con nueva generación
  EXPECT_NE(c, a);
  EXPECT_TRUE(em.alive(c));
  EXPECT_FALSE(em.has<Health>(c));  // sin componentes heredados
}

TEST(Entity, TransformAndEach) {
  gta67::EntityManager em;
  auto a = em.create();
  auto& t = em.add<gta67::Transform>(a);
  t.position = {1, 2, 3};
  t.yaw = 1.0f;
  EXPECT_FLOAT_EQ(em.get<gta67::Transform>(a)->position.y, 2.0f);
  int count = 0;
  em.eachAlive([&](gta67::EntityId id) {
    ++count;
    EXPECT_TRUE(em.alive(id));
  });
  EXPECT_EQ(count, 1);
  em.remove<gta67::Transform>(a);
  EXPECT_FALSE(em.has<gta67::Transform>(a));
  em.add<Tag>(a, Tag{9});
  em.destroy(a);
  auto d = em.create();
  EXPECT_FALSE(em.has<Tag>(d));
}
