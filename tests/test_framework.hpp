#pragma once

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace nb::test {

struct TestCase {
    std::string name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) {
        registry().push_back({name, fn});
    }
};

inline void fail(const char* expr, const char* file, int line) {
    std::ostringstream oss;
    oss << file << ":" << line << ": assertion failed: " << expr;
    throw std::runtime_error(oss.str());
}

} // namespace nb::test

#define NB_TEST(name)                                                       \
    static void nb_test_fn_##name();                                        \
    static ::nb::test::Registrar nb_test_reg_##name(#name, nb_test_fn_##name); \
    static void nb_test_fn_##name()

#define NB_EXPECT(expr)                                                     \
    do {                                                                    \
        if (!(expr)) {                                                      \
            ::nb::test::fail(#expr, __FILE__, __LINE__);                    \
        }                                                                   \
    } while (false)

#define NB_EXPECT_NEAR(a, b, eps)                                           \
    do {                                                                    \
        if (std::fabs((a) - (b)) > (eps)) {                                 \
            ::nb::test::fail(#a " ~= " #b, __FILE__, __LINE__);             \
        }                                                                   \
    } while (false)
