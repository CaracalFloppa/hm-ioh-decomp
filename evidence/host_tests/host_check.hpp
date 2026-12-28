/* host_check.hpp: the checks a host test makes (tools/test_host_systems.py). CHECK records a failure and goes on;
 * host_check_report prints the count and gives main's exit code. */
#ifndef HOST_CHECK_HPP
#define HOST_CHECK_HPP

#include <cstdio>

static int host_check_failures = 0;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::printf("%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond);                   \
            host_check_failures++;                                                                 \
        }                                                                                          \
    } while (0)

static inline int host_check_report(const char *name)
{
    if (host_check_failures) {
        std::printf("%s: %d check(s) failed\n", name, host_check_failures);
        return 1;
    }
    std::printf("%s: all checks passed\n", name);
    return 0;
}

#endif /* HOST_CHECK_HPP */
