#include "mini_test.h"

#include "gta67/core/config.h"

TEST(Config, ParseAndTyped) {
  gta67::Config c;
  const char* text =
      "# comentario\n"
      "name = gta67\n"
      "fps=30\n"
      "scale= 1.5\n"
      "fullscreen = true\n"
      "[gfx]\n"
      "vsync=off\n"
      "malformed line\n";
  EXPECT_EQ(c.loadFromString(text), 5);
  EXPECT_TRUE(c.has("name"));
  EXPECT_EQ(c.getString("name"), "gta67");
  EXPECT_EQ(c.getInt("fps"), 30);
  EXPECT_FLOAT_EQ(c.getDouble("scale"), 1.5);
  EXPECT_TRUE(c.getBool("fullscreen"));
  EXPECT_FALSE(c.getBool("gfx.vsync"));
  EXPECT_EQ(c.getString("missing", "dflt"), "dflt");
  EXPECT_EQ(c.getInt("name", 7), 7);  // no numérico -> def
  c.set("fps", "60");
  EXPECT_EQ(c.getInt("fps"), 60);
}
