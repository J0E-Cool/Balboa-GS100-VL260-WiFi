#include "test_runner.h"
#include <chrono>
#include <iomanip>

void TestRunner::addTest(const std::string& name, TestFunction test) {
    tests.emplace_back(name, test);
}

int TestRunner::runAllTests() {
    int passed = 0;
    int failed = 0;
    
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "Running " << tests.size() << " tests...\n";
    std::cout << std::string(60, '=') << "\n\n";
    
    for (const auto& [name, testFunc] : tests) {
        auto start = std::chrono::high_resolution_clock::now();
        
        try {
            testFunc();
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            
            results.emplace_back(name, true, "", duration);
            std::cout << "✓ " << std::setw(50) << std::left << name 
                     << " (" << duration << "ms)\n";
            passed++;
        } catch (const std::exception& e) {
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            
            results.emplace_back(name, false, e.what(), duration);
            std::cout << "✗ " << std::setw(50) << std::left << name 
                     << " (" << duration << "ms)\n";
            std::cout << "  └─ " << e.what() << "\n\n";
            failed++;
        }
    }
    
    printSummary();
    
    return (failed == 0) ? 0 : 1;
}

void TestRunner::printSummary() const {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "Test Summary\n";
    std::cout << std::string(60, '=') << "\n";
    
    int passed = 0;
    int failed = 0;
    double totalTime = 0.0;
    
    for (const auto& result : results) {
        if (result.passed) {
            passed++;
        } else {
            failed++;
        }
        totalTime += result.executionTimeMs;
    }
    
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";
    std::cout << "Total:  " << results.size() << "\n";
    std::cout << "Time:   " << totalTime << "ms\n";
    std::cout << std::string(60, '=') << "\n\n";
    
    if (failed > 0) {
        std::cout << "FAILED - " << failed << " test(s) did not pass\n";
    } else {
        std::cout << "SUCCESS - All tests passed!\n";
    }
}
