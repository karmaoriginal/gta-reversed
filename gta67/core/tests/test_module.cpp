#include "mini_test.h"

#include <string>
#include <vector>

#include "gta67/core/log.h"
#include "gta67/core/module.h"

namespace {
std::vector<std::string> g_order;

class Mod : public gta67::IModule {
 public:
  Mod(std::string n, std::vector<std::string> d, bool ok = true)
      : name_(std::move(n)), deps_(std::move(d)), ok_(ok) {}
  const char* name() const override { return name_.c_str(); }
  std::vector<std::string> dependencies() const override { return deps_; }
  bool init(const gta67::ModuleContext&) override {
    g_order.push_back("init:" + name_);
    return ok_;
  }
  void update(double) override { g_order.push_back("update:" + name_); }
  void shutdown() override { g_order.push_back("down:" + name_); }

 private:
  std::string name_;
  std::vector<std::string> deps_;
  bool ok_;
};
}  // namespace

TEST(Module, TopoOrderAndShutdown) {
  g_order.clear();
  gta67::ModuleRegistry r;
  r.add(std::make_unique<Mod>("c", std::vector<std::string>{"b"}));
  r.add(std::make_unique<Mod>("a", std::vector<std::string>{}));
  r.add(std::make_unique<Mod>("b", std::vector<std::string>{"a"}));
  gta67::ModuleContext ctx;
  EXPECT_TRUE(r.initAll(ctx));
  r.updateAll(0.016);
  r.shutdownAll();
  // init: a,b,c ; shutdown inverso al final
  EXPECT_EQ(g_order.size(), 3u + 3u + 3u);
  EXPECT_EQ(g_order[0], "init:a");
  EXPECT_EQ(g_order[6], "down:c");
  EXPECT_EQ(g_order[8], "down:a");
  EXPECT_TRUE(!r.initialized());
}

TEST(Module, MissingDepAndCycle) {
  gta67::ModuleContext ctx;
  {
    gta67::ModuleRegistry r;
    r.add(std::make_unique<Mod>("x", std::vector<std::string>{"nope"}));
    EXPECT_FALSE(r.initAll(ctx));
    EXPECT_TRUE(gta67::hasLastError());
    gta67::clearLastError();
  }
  {
    gta67::ModuleRegistry r;
    r.add(std::make_unique<Mod>("a", std::vector<std::string>{"b"}));
    r.add(std::make_unique<Mod>("b", std::vector<std::string>{"a"}));
    EXPECT_FALSE(r.initAll(ctx));
    gta67::clearLastError();
  }
  {
    g_order.clear();
    gta67::ModuleRegistry r;
    r.add(std::make_unique<Mod>("a", std::vector<std::string>{}));
    r.add(std::make_unique<Mod>("b", std::vector<std::string>{"a"}, false));
    EXPECT_FALSE(r.initAll(ctx));  // b falla -> a se apaga
    EXPECT_EQ(g_order.back(), "down:a");
    gta67::clearLastError();
  }
}
