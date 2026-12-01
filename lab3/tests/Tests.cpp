#include "Tests.hpp"

namespace {

int testsPassed = 0;

}

void RunTest(const char* name, void (*test)()) {
    test();
    ++testsPassed;
    std::cout << "  ok  " << name << "\n";
}

void RunAllTests() {
    testsPassed = 0;
    RunGraphTests();
    RunComponentsTests();
    RunSpanningTests();
    RunTopologyTests();
    RunDeliveryTests();
    std::cout << "\nВсе тесты пройдены: " << testsPassed << std::endl;
}
