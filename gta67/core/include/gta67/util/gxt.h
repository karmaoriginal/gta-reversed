#pragma once

// Origen: source/game_sa/GxtChar.{h,cpp} @ 7beed6d (tabla GXT->UTF-8).
// Adaptación: API segura con std::string/vector (sin buffers estáticos ni
// NOTSA_UNREACHABLE); bytes no mapeables -> se omiten y devuelve false.
// Secuencias UTF-8 escritas con escapes explícitos (mismo contenido).

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace gta67 {
namespace util {

using GxtChar = std::uint8_t;  // carácter GXT de 8 bits

struct GxtMapEntry {
  std::uint8_t code;
  const char* utf8;
};

// 52 entradas, mismo orden/contenido que el original.
inline constexpr GxtMapEntry kGxtUtf8Map[] = {
    {0xB1, "\xC2\xB4"}, {0xAF, "\xC2\xBF"}, {0x80, "\xC3\x80"}, {0x81, "\xC3\x81"},
    {0x82, "\xC3\x82"}, {0x83, "\xC3\x84"}, {0x84, "\xC3\x86"}, {0x85, "\xC3\x87"},
    {0x86, "\xC3\x88"}, {0x87, "\xC3\x89"}, {0x88, "\xC3\x8A"}, {0x89, "\xC3\x8B"},
    {0x8A, "\xC3\x8C"}, {0x8B, "\xC3\x8D"}, {0x8C, "\xC3\x8E"}, {0x8D, "\xC3\x8F"},
    {0xAD, "\xC3\x91"}, {0x8E, "\xC3\x92"}, {0x8F, "\xC3\x93"}, {0x90, "\xC3\x94"},
    {0x91, "\xC3\x96"}, {0x92, "\xC3\x99"}, {0x93, "\xC3\x9A"}, {0x94, "\xC3\x9B"},
    {0x95, "\xC3\x9C"}, {0x96, "\xC3\x9F"}, {0x97, "\xC3\xA0"}, {0x98, "\xC3\xA1"},
    {0x99, "\xC3\xA2"}, {0x9A, "\xC3\xA4"}, {0x9B, "\xC3\xA6"}, {0x9C, "\xC3\xA7"},
    {0x9D, "\xC3\xA8"}, {0x9E, "\xC3\xA9"}, {0x9F, "\xC3\xAA"}, {0xA0, "\xC3\xAB"},
    {0xA1, "\xC3\xAC"}, {0xA2, "\xC3\xAD"}, {0xA3, "\xC3\xAE"}, {0xA4, "\xC3\xAF"},
    {0xAE, "\xC3\xB1"}, {0xA5, "\xC3\xB2"}, {0xA6, "\xC3\xB3"}, {0xA7, "\xC3\xB4"},
    {0xA8, "\xC3\xB6"}, {0xA9, "\xC3\xB9"}, {0xAA, "\xC3\xBA"}, {0xAB, "\xC3\xBB"},
    {0xAC, "\xC3\xBC"}, {0x5B, "<"}, {0x5D, ">"}, {0x5E, "\xC2\xA1"},
};
inline constexpr std::size_t kGxtUtf8MapSize = sizeof(kGxtUtf8Map) / sizeof(kGxtUtf8Map[0]);

inline const char* findUtf8(std::uint8_t code) {
  for (std::size_t i = 0; i < kGxtUtf8MapSize; ++i)
    if (kGxtUtf8Map[i].code == code) return kGxtUtf8Map[i].utf8;
  return nullptr;
}

// ASCII -> GXT (copia byte a byte + NUL).
inline std::vector<GxtChar> asciiToGxt(std::string_view src) {
  std::vector<GxtChar> out(src.size() + 1);
  for (std::size_t i = 0; i < src.size(); ++i) out[i] = static_cast<GxtChar>(src[i]);
  out[src.size()] = 0;
  return out;
}

// GXT (NUL-terminado) -> UTF-8. false si hubo bytes no mapeables (se omiten).
inline bool gxtToUtf8(const GxtChar* src, std::string& out) {
  out.clear();
  if (!src) return false;
  bool ok = true;
  for (std::size_t i = 0; src[i]; ++i) {
    const std::uint8_t c = src[i];
    // El mapa va PRIMERO (como el original): 0x5B/0x5D/0x5E (<0x80) están
    // mapeados a "<", ">" e "¡" respectivamente.
    if (const char* u = findUtf8(c)) {
      out += u;
    } else if (c < 0x80) {
      out += static_cast<char>(c);
    } else {
      ok = false;  // byte inválido: se omite (el original abortaba)
    }
  }
  return ok;
}

inline std::size_t gxtLen(const GxtChar* s) {
  std::size_t n = 0;
  if (s)
    while (s[n]) ++n;
  return n;
}

}  // namespace util
}  // namespace gta67
