#pragma once

#include <memory>
#include <string>

#include "../../../lab1/src/base/DynamicArray.hpp"
#include "../../../lab1/src/interfaces/IDictionary.hpp"
#include "../../../lab1/src/interfaces/IEnumerable.hpp"

#include "../text/TextLayout.hpp"

using Pages = std::shared_ptr<DynamicArray<int>>;
using Index = IDictionary<std::string, Pages>;

std::string NormalizeWord(const std::string& word);

void BuildIndex(const Layout& layout, Index& index);

DynamicArray<std::string> SortedWords(const IEnumerable<std::string>& keys);

std::string PagesText(const DynamicArray<int>& pages);
