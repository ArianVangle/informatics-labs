#pragma once

#include <cassert>
#include <exception>
#include <iostream>

void RunTest(const char* name, void (*test)());

template <typename Func>
bool Throws(Func func) {
    try {
        func();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

void RunLayoutTests();
void RunIndexTests();
void RunHashTableTests();

void RunAllTests();
