#pragma once

#include <cstddef>
#include <ostream>
#include <string>

#include "../../../lab1/src/base/DynamicArray.hpp"
#include "../../../lab1/src/collections/Dictionary.hpp"

#include "../index/AlphabeticIndex.hpp"
#include "../collections/HashTable.hpp"
#include "../text/TextLayout.hpp"

using TreeIndex = Dictionary<std::string, Pages>;
using HashIndex = HashTable<std::string, Pages>;

DynamicArray<std::string> GenerateWords(size_t count, size_t vocabulary, size_t minLength,
                                        size_t maxLength, unsigned seed);
std::string JoinWords(const DynamicArray<std::string>& words, size_t perLine);

struct Timing {
    double buildMs = 0;
    double searchMs = 0;
    double sortMs = 0;
};

Timing MeasureTree(const Layout& layout);
Timing MeasureHash(const Layout& layout);

bool RunBenchmark(bool quick, std::ostream& out);
