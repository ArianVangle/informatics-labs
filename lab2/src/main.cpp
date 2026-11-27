#include <iostream>
#include <string>

#include "benchmark/Benchmark.hpp"
#include "ui/Gui.hpp"
#include "../tests/Tests.hpp"
#include "ui/Ui.hpp"

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "tests") {
        RunAllTests();
        return 0;
    }
    if (mode == "benchmark") {
        return RunBenchmark(argc > 2 && std::string(argv[2]) == "quick", std::cout) ? 0 : 1;
    }
    if (mode == "console") {
        RunUi();
        return 0;
    }
    return RunGui(argc, argv);
}
