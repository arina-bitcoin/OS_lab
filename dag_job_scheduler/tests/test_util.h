#ifndef TEST_UTIL_H
#define TEST_UTIL_H

#include <stdio.h>
#include <time.h>

static int g_test_failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        if (!(cond)) {                                                   \
            fprintf(stderr, "CHECK FAILED %s:%d: %s\n",                  \
                    __FILE__, __LINE__, #cond);                          \
            g_test_failures++;                                           \
        }                                                                \
    } while (0)

#define CONFIG_PATH(name) (TEST_CONFIG_DIR "/" name)

static inline long long test_now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000L;
}

#define TEST_RESULT()                                                    \
    (g_test_failures == 0                                                \
         ? (printf("OK\n"), 0)                                           \
         : (printf("%d check(s) failed\n", g_test_failures), 1))

#endif
