// Minimal self-contained unit-test framework (no external dependencies).
//
//   TEST_CASE(my_feature) {
//       CHECK(1 + 1 == 2);
//       CHECK_EQ(compute(), 42);
//       CHECK_THROWS_AS(f(), std::out_of_range);
//   }
//
// Test cases register themselves at start-up; tests/test_main.cpp runs them.
// A failing CHECK is recorded and the test case continues; an uncaught
// exception fails the test case.
#pragma once

#include <concepts>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ads_test {

struct TestCase {
    const char* name;
    void (*run)();
};

struct State {
    std::vector<TestCase> cases;
    std::size_t checks = 0;
    std::size_t failed_checks = 0;
};

inline State& state() {
    static State instance;
    return instance;
}

struct Registrar {
    Registrar(const char* name, void (*run)()) { state().cases.push_back({name, run}); }
};

inline void record_failure(const char* file, int line, const std::string& message) {
    ++state().failed_checks;
    std::cerr << "  FAILED " << file << ':' << line << ": " << message << '\n';
}

template <typename T>
std::string show(const T& value) {
    if constexpr (requires(std::ostream& os, const T& v) { os << v; }) {
        std::ostringstream out;
        out << value;
        return out.str();
    } else {
        return "<value>";
    }
}

// Equality that never triggers sign-compare warnings for integer operands.
template <typename A, typename B>
bool equal(const A& a, const B& b) {
    if constexpr (std::integral<A> && std::integral<B> && !std::same_as<A, bool> && !std::same_as<B, bool>) {
        return std::cmp_equal(a, b);
    } else {
        return a == b;
    }
}

template <typename A, typename B>
void check_equal(const char* file, int line, const char* actual_text, const char* expected_text, const A& actual,
                 const B& expected) {
    ++state().checks;
    if (!equal(actual, expected)) {
        record_failure(file, line,
                       std::string("CHECK_EQ(") + actual_text + ", " + expected_text + "): got " + show(actual) +
                           ", expected " + show(expected));
    }
}

}  // namespace ads_test

#define ADS_CONCAT_INNER(a, b) a##b
#define ADS_CONCAT(a, b) ADS_CONCAT_INNER(a, b)

#define TEST_CASE(name)                                                                  \
    static void name();                                                                  \
    static const ::ads_test::Registrar ADS_CONCAT(ads_registrar_, name)(#name, &name);   \
    static void name()

#define CHECK(expr)                                                              \
    do {                                                                         \
        ++::ads_test::state().checks;                                            \
        if (!(expr)) {                                                           \
            ::ads_test::record_failure(__FILE__, __LINE__, "CHECK(" #expr ")");  \
        }                                                                        \
    } while (false)

// Operands are passed to a function (not bound to named references in the
// macro) so that temporaries such as `opt.value()` stay alive for the comparison.
#define CHECK_EQ(actual, expected) \
    ::ads_test::check_equal(__FILE__, __LINE__, #actual, #expected, (actual), (expected))

#define CHECK_THROWS_AS(expr, ExceptionType)                                                     \
    do {                                                                                         \
        ++::ads_test::state().checks;                                                            \
        try {                                                                                    \
            (void)(expr);                                                                        \
            ::ads_test::record_failure(__FILE__, __LINE__, #expr " did not throw");              \
        } catch (const ExceptionType&) {                                                         \
        } catch (...) {                                                                          \
            ::ads_test::record_failure(__FILE__, __LINE__,                                       \
                                       #expr " threw an exception of another type");             \
        }                                                                                        \
    } while (false)
