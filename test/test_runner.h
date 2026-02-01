#ifndef BALBOA_TEST_RUNNER_H
#define BALBOA_TEST_RUNNER_H

#include <string>
#include <vector>
#include <iostream>
#include <functional>
#include <cmath>

/**
 * Simple C++ Unit Test Framework for Balboa Interface
 * No external dependencies - runs standalone on Linux
 */

class TestResult {
public:
    std::string testName;
    bool passed;
    std::string errorMessage;
    double executionTimeMs;
    
    TestResult(const std::string& name, bool success, const std::string& error = "", double time = 0.0)
        : testName(name), passed(success), errorMessage(error), executionTimeMs(time) {}
};

class TestRunner {
public:
    using TestFunction = std::function<void()>;
    
    static TestRunner& getInstance() {
        static TestRunner instance;
        return instance;
    }
    
    void addTest(const std::string& name, TestFunction test);
    int runAllTests();
    void printSummary() const;
    
private:
    std::vector<std::pair<std::string, TestFunction>> tests;
    std::vector<TestResult> results;
    
    TestRunner() = default;
};

// Assertion helpers
class Assert {
public:
    static void equals(const std::string& message, float expected, float actual, float tolerance = 0.01f) {
        if (std::abs(expected - actual) > tolerance) {
            throw std::runtime_error(message + ": expected " + std::to_string(expected) + 
                                   ", got " + std::to_string(actual));
        }
    }
    
    static void equals(const std::string& message, int expected, int actual) {
        if (expected != actual) {
            throw std::runtime_error(message + ": expected " + std::to_string(expected) + 
                                   ", got " + std::to_string(actual));
        }
    }
    
    static void equals(const std::string& message, bool expected, bool actual) {
        if (expected != actual) {
            throw std::runtime_error(message + ": expected " + (expected ? "true" : "false") + 
                                   ", got " + (actual ? "true" : "false"));
        }
    }
    
    static void equals(const std::string& message, const std::string& expected, const std::string& actual) {
        if (expected != actual) {
            throw std::runtime_error(message + ": expected \"" + expected + "\", got \"" + actual + "\"");
        }
    }
    
    static void isTrue(const std::string& message, bool value) {
        if (!value) {
            throw std::runtime_error(message + ": expected true, got false");
        }
    }
    
    static void isFalse(const std::string& message, bool value) {
        if (value) {
            throw std::runtime_error(message + ": expected false, got true");
        }
    }
    
    static void fail(const std::string& message) {
        throw std::runtime_error(message);
    }
};

// Macro for easy test registration
#define REGISTER_TEST(name) \
    void test_##name(); \
    namespace { \
        struct Register##name { \
            Register##name() { \
                TestRunner::getInstance().addTest(#name, &test_##name); \
            } \
        } register_##name; \
    } \
    void test_##name()

#endif
