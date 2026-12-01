#ifndef AILLIO_TEST_HARNESS_H
#define AILLIO_TEST_HARNESS_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

static int g_failures = 0;
static int g_tests = 0;

#define TEST_CASE(name) static void name(void)
#define RUN_TEST(fn) do { \
  printf("RUN  %s\n", #fn); \
  g_tests++; \
  fn(); \
} while (0)

#define EXPECT_EQ(a, b) do { \
  long long _a = (long long)(a), _b = (long long)(b); \
  if (_a != _b) { \
    printf("  FAIL %s:%d: %s (%lld) != %s (%lld)\n", __FILE__, __LINE__, #a, _a, #b, _b); \
    g_failures++; \
  } \
} while (0)

#define EXPECT_TRUE(x) EXPECT_EQ(!!(x), 1)
#define EXPECT_MEMEQ(a, b, n) do { \
  if (memcmp((a), (b), (n)) != 0) { \
    printf("  FAIL %s:%d: memcmp %s %s\n", __FILE__, __LINE__, #a, #b); \
    g_failures++; \
  } \
} while (0)

#define EXPECT_NEAR(a, b, eps) do { \
  double _a = (double)(a), _b = (double)(b), _e = (double)(eps); \
  if (fabs(_a - _b) > _e) { \
    printf("  FAIL %s:%d: %s (%g) !~ %s (%g)\n", __FILE__, __LINE__, #a, _a, #b, _b); \
    g_failures++; \
  } \
} while (0)

#endif