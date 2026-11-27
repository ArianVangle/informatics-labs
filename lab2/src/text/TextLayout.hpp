#pragma once

#include <cstddef>
#include <string>

#include "../../../lab1/src/base/DynamicArray.hpp"

struct Layout {
    DynamicArray<std::string> lines;
    DynamicArray<int> linePages;
    DynamicArray<std::string> words;
    DynamicArray<int> wordPages;
    int pageCount = 0;
};

size_t TextLength(const std::string& text);
size_t PageCapacity(int page, size_t pageSize);
Layout MakeLayout(const std::string& text, size_t pageSize, size_t lineWidth);
