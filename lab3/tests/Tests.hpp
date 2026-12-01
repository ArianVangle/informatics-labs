#pragma once

#include <cassert>
#include <exception>
#include <iostream>
#include <string>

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

template <typename Func>
std::string ErrorOf(Func func) {
    try {
        func();
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

void RunGraphTests();
void RunComponentsTests();
void RunSpanningTests();
void RunTopologyTests();
void RunDeliveryTests();

void RunAllTests();
