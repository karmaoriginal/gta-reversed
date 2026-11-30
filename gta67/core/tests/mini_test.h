#pragma once

// Mini framework de tests (sin dependencias externas).
// Uso: TEST(Suite, Nombre) { EXPECT_TRUE(...); }  // NOLINT

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace minitest {

struct Case {
  const char* suite;
  const char* name;
  void (*fn)();
};

inline std::vector<Case>& registry() {
  static std::vector<Case> r;
  return r;
}
inline int& failures() {
  static int f = 0;
  return f;
}
inline std::string& current() {
  static std::string c;
  return c;
}
inline int& caseFailures() {
  static int f = 0;
  return f;
}

struct Registrar {
  Registrar(const char* s, const char* n, void (*f)()) { registry().push_back({s, n, f}); }
};

inline void fail(const char* file, int line, const std::string& msg) {
  std::printf("    %s:%d: %s\n", file, line, msg.c_str());
  ++failures();
  ++caseFailures();
}

inline int runAll() {
  int ran = 0;
  for (const auto& c : registry()) {
    current() = std::string(c.suite) + "." + c.name;
    caseFailures() = 0;
    c.fn();
    ++ran;
    std::printf("[%s] %s\n", caseFailures() ? " FAIL " : "  OK  ", current().c_str());
  }
  std::printf("== %d tests, %d failures ==\n", ran, failures());
  return failures() ? 1 : 0;
}

}  // namespace minitest

#define TEST(suite, name)                                            \
  static void suite##_##name##_fn();                                 \
  static ::minitest::Registrar suite##_##name##_reg(#suite, #name,   \
                                                    suite##_##name##_fn); \
  static void suite##_##name##_fn()

#define EXPECT_TRUE(c) \
  do { if (!(c)) ::minitest::fail(__FILE__, __LINE__, "EXPECT_TRUE(" #c ")"); } while (0)
#define EXPECT_FALSE(c) \
  do { if (c) ::minitest::fail(__FILE__, __LINE__, "EXPECT_FALSE(" #c ")"); } while (0)
#define EXPECT_EQ(a, b) \
  do { if (!((a) == (b))) ::minitest::fail(__FILE__, __LINE__, "EXPECT_EQ(" #a ", " #b ")"); } while (0)
#define EXPECT_NE(a, b) \
  do { if (!((a) != (b))) ::minitest::fail(__FILE__, __LINE__, "EXPECT_NE(" #a ", " #b ")"); } while (0)
#define EXPECT_LT(a, b) \
  do { if (!((a) < (b))) ::minitest::fail(__FILE__, __LINE__, "EXPECT_LT(" #a ", " #b ")"); } while (0)
#define EXPECT_GT(a, b) \
  do { if (!((a) > (b))) ::minitest::fail(__FILE__, __LINE__, "EXPECT_GT(" #a ", " #b ")"); } while (0)
#define EXPECT_FLOAT_EQ(a, b)                                                            \
  do {                                                                                   \
    const double _d = static_cast<double>(a) - static_cast<double>(b);                   \
    if (!(std::fabs(_d) <= 1e-5))                                                        \
      ::minitest::fail(__FILE__, __LINE__, "EXPECT_FLOAT_EQ(" #a ", " #b ")");            \
  } while (0)
