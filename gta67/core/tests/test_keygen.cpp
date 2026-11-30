#include "mini_test.h"

#include "gta67/util/keygen.h"

// Vectores generados por implementación independiente (tools/check_keygen.py,
// zlib.crc32 ^ 0xFFFFFFFF). Relación verificada, no copiada a ciegas.
TEST(KeyGen, Vectors) {
  using gta67::util::KeyGen;
  EXPECT_EQ(KeyGen::getKey(""), 0xFFFFFFFFu);
  EXPECT_EQ(KeyGen::getKey("a"), 0x174841BCu);
  EXPECT_EQ(KeyGen::getKey("abc"), 0xCADBBE3Du);
  EXPECT_EQ(KeyGen::getKey("LANDSTAL"), 0xBAB749B3u);
  EXPECT_EQ(KeyGen::getKey("landstal"), 0x7C84D5FFu);
  EXPECT_EQ(KeyGen::getKey("player"), 0x67E6859Au);
  EXPECT_EQ(KeyGen::getKey("DATA\\GTA.DAT"), 0x1A2CC298u);
  EXPECT_EQ(KeyGen::getKey("sweet"), 0x70B929D4u);
  EXPECT_EQ(KeyGen::getKey("GTA67"), 0xD798C7C3u);
  EXPECT_EQ(KeyGen::getKey("desert1"), 0xBA214B46u);
}

TEST(KeyGen, UppercaseAndAppend) {
  using gta67::util::KeyGen;
  EXPECT_EQ(KeyGen::getUppercaseKey("landstal"), 0xBAB749B3u);
  EXPECT_EQ(KeyGen::getUppercaseKey("sweet"), 0x87EDEB64u);
  EXPECT_EQ(KeyGen::getUppercaseKey("GTA67"), 0xD798C7C3u);
  // Append equivale a hashear concatenado.
  const auto part = KeyGen::getKey("ab");
  EXPECT_EQ(KeyGen::appendStringToKey(part, "c"), KeyGen::getKey("abc"));
  // Versión con tamaño ignora el resto.
  EXPECT_EQ(KeyGen::getKey("abcXXX", 3), KeyGen::getKey("abc"));
  // Constexpr: compila en tiempo de compilación.
  static_assert(KeyGen::getKey("abc") == 0xCADBBE3Du, "constexpr crc");
}
