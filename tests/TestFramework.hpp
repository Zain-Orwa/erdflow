// ERDFlow — Tests
//
// A deliberately small self-registering test runner. Phase 1 needs a test
// target that runs on all three platforms without adding a dependency before
// the build story is settled; a fuller framework can replace this later
// without touching the tests themselves.

#pragma once

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace erdflow::test {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> body) {
        registry().push_back(TestCase{name, std::move(body)});
    }
};

inline void reportFailure(const char* file, int line, const std::string& message) {
    ++failureCount();
    std::cout << "    FAIL " << file << ":" << line << "  " << message << "\n";
}

inline int runAll() {
    std::size_t failedTests = 0;

    for (const auto& test : registry()) {
        const int before = failureCount();
        std::cout << "[ RUN  ] " << test.name << "\n";
        test.body();
        const bool passed = failureCount() == before;
        if (!passed) ++failedTests;
        std::cout << (passed ? "[  OK  ] " : "[ FAIL ] ") << test.name << "\n";
    }

    std::cout << "\n"
              << registry().size() - failedTests << " / " << registry().size()
              << " tests passed\n";
    return failedTests == 0 ? 0 : 1;
}

} // namespace erdflow::test

#define ERDFLOW_TEST(name)                                                              \
    static void name();                                                                 \
    static ::erdflow::test::Registrar registrar_##name(#name, name);                     \
    static void name()

#define CHECK(condition)                                                                \
    do {                                                                                \
        if (!(condition)) {                                                             \
            ::erdflow::test::reportFailure(__FILE__, __LINE__, "expected: " #condition); \
        }                                                                               \
    } while (false)

#define CHECK_EQ(actual, expected)                                                      \
    do {                                                                                \
        const auto& actualValue = (actual);                                             \
        const auto& expectedValue = (expected);                                         \
        if (!(actualValue == expectedValue)) {                                          \
            ::erdflow::test::reportFailure(__FILE__, __LINE__,                          \
                                           #actual " != " #expected);                   \
        }                                                                               \
    } while (false)

/// Asserts that a domain Result carries a value.
#define CHECK_OK(result)                                                                \
    do {                                                                                \
        const auto& checked = (result);                                                 \
        if (!checked.ok()) {                                                            \
            ::erdflow::test::reportFailure(__FILE__, __LINE__,                          \
                                           std::string("unexpected failure: ")          \
                                               + checked.error().detail);               \
        }                                                                               \
    } while (false)

/// Asserts that a domain Result carries the given error code.
#define CHECK_ERR(result, expectedCode)                                                 \
    do {                                                                                \
        const auto& checked = (result);                                                 \
        if (checked.ok()) {                                                             \
            ::erdflow::test::reportFailure(__FILE__, __LINE__,                          \
                                           "expected failure " #expectedCode);          \
        } else if (checked.error().code != (expectedCode)) {                            \
            ::erdflow::test::reportFailure(__FILE__, __LINE__,                          \
                                           "wrong error code, wanted " #expectedCode);  \
        }                                                                               \
    } while (false)
