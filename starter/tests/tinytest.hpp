// tinytest.hpp - a very small test helper used by this kit.
// You do not need to change this file. Write tests like this:
//
//   #include "tinytest.hpp"
//   TEST(adds_two_numbers) { CHECK_EQ(1 + 1, 2); }
//   TINYTEST_MAIN
//
#pragma once

#include <cmath>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace tinytest {

struct Case {
    const char* name;
    void (*fn)();
};

inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}

inline int& failed_checks() {
    static int n = 0;
    return n;
}

struct Register {
    Register(const char* name, void (*fn)()) { cases().push_back({name, fn}); }
};

inline void fail(const char* file, int line, const std::string& message) {
    ++failed_checks();
    std::cout << "    FAIL " << file << ":" << line << ": " << message << std::endl;
}

template <class A, class B>
std::string describe(const A& actual, const B& expected) {
    std::ostringstream os;
    os << "expected [" << expected << "] but got [" << actual << "]";
    return os.str();
}

inline int run_all() {
    int failed_cases = 0;
    for (const Case& c : cases()) {
        const int before = failed_checks();
        std::cout << "[ RUN  ] " << c.name << std::endl;
        try {
            c.fn();
        } catch (const std::exception& e) {
            fail("(test body)", 0, std::string("unexpected exception: ") + e.what());
        } catch (...) {
            fail("(test body)", 0, "unexpected non-standard exception");
        }
        const bool ok = failed_checks() == before;
        if (!ok) ++failed_cases;
        std::cout << (ok ? "[  OK  ] " : "[ FAIL ] ") << c.name << std::endl;
    }
    const auto total = static_cast<int>(cases().size());
    std::cout << (total - failed_cases) << " of " << total << " tests passed" << std::endl;
    return failed_cases == 0 ? 0 : 1;
}

}  // namespace tinytest

#define TT_CAT2(a, b) a##b
#define TT_CAT(a, b) TT_CAT2(a, b)

#define TEST(name)                                                         \
    static void name();                                                    \
    static ::tinytest::Register TT_CAT(tt_register_, name)(#name, &name);  \
    static void name()

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) ::tinytest::fail(__FILE__, __LINE__, "CHECK(" #cond ") is false"); \
    } while (0)

#define CHECK_EQ(actual, expected)                                                       \
    do {                                                                                 \
        const auto& tt_a = (actual);                                                     \
        const auto& tt_e = (expected);                                                   \
        if (!(tt_a == tt_e))                                                             \
            ::tinytest::fail(__FILE__, __LINE__,                                         \
                             std::string(#actual ": ") + ::tinytest::describe(tt_a, tt_e)); \
    } while (0)

#define CHECK_NEAR(actual, expected, tolerance)                                          \
    do {                                                                                 \
        const double tt_a = static_cast<double>(actual);                                 \
        const double tt_e = static_cast<double>(expected);                               \
        if (!(std::fabs(tt_a - tt_e) <= (tolerance)))                                    \
            ::tinytest::fail(__FILE__, __LINE__,                                         \
                             std::string(#actual ": ") + ::tinytest::describe(tt_a, tt_e) + \
                                 " (tolerance " #tolerance ")");                         \
    } while (0)

#define CHECK_THROWS(expr)                                                               \
    do {                                                                                 \
        bool tt_threw = false;                                                           \
        try {                                                                            \
            (void)(expr);                                                                \
        } catch (...) {                                                                  \
            tt_threw = true;                                                             \
        }                                                                                \
        if (!tt_threw) ::tinytest::fail(__FILE__, __LINE__, "expected an exception from " #expr); \
    } while (0)

#define TINYTEST_MAIN \
    int main() { return ::tinytest::run_all(); }
