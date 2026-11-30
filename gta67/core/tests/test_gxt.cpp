#include "mini_test.h"

#include "gta67/util/gxt.h"

TEST(Gxt, AsciiRoundtrip) {
  auto g = gta67::util::asciiToGxt("HELLO GTA67");
  EXPECT_EQ(g.size(), 12u);  // 11 + NUL
  EXPECT_EQ(gta67::util::gxtLen(g.data()), 11u);
  std::string out;
  EXPECT_TRUE(gta67::util::gxtToUtf8(g.data(), out));
  EXPECT_EQ(out, "HELLO GTA67");
  std::string empty;
  EXPECT_TRUE(gta67::util::gxtToUtf8(gta67::util::asciiToGxt("").data(), empty));
  EXPECT_EQ(empty, "");
}

TEST(Gxt, MappedCodepoints) {
  // Spot-checks contra UTF-8 conocido (é=C3 A9, ¿=C2 BF, Ñ=C3 91, ¡=C2 A1).
  const gta67::util::GxtChar word[] = {0x9E, 0xAF, 0xAD, 0x5E, 0};
  std::string out;
  EXPECT_TRUE(gta67::util::gxtToUtf8(word, out));
  EXPECT_EQ(out, "\xC3\xA9\xC2\xBF\xC3\x91\xC2\xA1");
  const gta67::util::GxtChar lt[] = {0x5B, 0x41, 0x5D, 0};
  EXPECT_TRUE(gta67::util::gxtToUtf8(lt, out));
  EXPECT_EQ(out, "<A>");
}

TEST(Gxt, InvalidBytes) {
  const gta67::util::GxtChar bad[] = {0x41, 0xFF, 0x42, 0};  // 0xFF sin mapeo
  std::string out;
  EXPECT_FALSE(gta67::util::gxtToUtf8(bad, out));
  EXPECT_EQ(out, "AB");  // se omite el inválido, no aborta
  EXPECT_FALSE(gta67::util::gxtToUtf8(nullptr, out));
}
