/*
 * test.h - 30-line unit test helper (no external framework needed)
 */
#ifndef TEST_H
#define TEST_H

#include <stdio.h>
#include <string.h>

static int t_fail, t_pass;
static const char *t_case = "";

#define TEST(name)  static void name(void)
#define RUN(name)   do { t_case = #name; int f0 = t_fail; name();                  \
                         printf("  %-46s %s\n", #name, t_fail == f0 ? "PASS" : "FAIL"); } while (0)

#define CHECK(cond) do { if (cond) t_pass++; else { t_fail++;                        \
        printf("    [%s] %s:%d  CHECK(%s)\n", t_case, __FILE__, __LINE__, #cond); } } while (0)

#define CHECK_EQ(a, b) do { long long _a = (long long)(a), _b = (long long)(b);       \
        if (_a == _b) t_pass++; else { t_fail++;                                      \
        printf("    [%s] %s:%d  %s == %lld, expected %s == %lld\n",                    \
               t_case, __FILE__, __LINE__, #a, _a, #b, _b); } } while (0)

#define CHECK_STR(a, b) do { const char *_a = (a), *_b = (b);                         \
        if (strcmp(_a, _b) == 0) t_pass++; else { t_fail++;                           \
        printf("    [%s] %s:%d  got \"%s\", expected \"%s\"\n",                         \
               t_case, __FILE__, __LINE__, _a, _b); } } while (0)

#define TEST_MAIN_END() do { printf("  -> %d checks passed, %d failed\n", t_pass, t_fail); \
                             return t_fail ? 1 : 0; } while (0)

#endif
