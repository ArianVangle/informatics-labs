#include "AlphabeticIndex.hpp"

#include <algorithm>
#include <cctype>

namespace {

const std::string kMarks[] = {"«", "»", "„", "“", "”", "—", "–", "…"};

size_t MarkAtStart(const std::string& word) {
    if (!word.empty() && std::ispunct(static_cast<unsigned char>(word.front()))) {
        return 1;
    }
    for (const std::string& mark : kMarks) {
        if (word.starts_with(mark)) {
            return mark.size();
        }
    }
    return 0;
}

size_t MarkAtEnd(const std::string& word) {
    if (!word.empty() && std::ispunct(static_cast<unsigned char>(word.back()))) {
        return 1;
    }
    for (const std::string& mark : kMarks) {
        if (word.ends_with(mark)) {
            return mark.size();
        }
    }
    return 0;
}

}

std::string NormalizeWord(const std::string& word) {
    std::string result = word;
    for (size_t n = MarkAtStart(result); n > 0; n = MarkAtStart(result)) {
        result.erase(0, n);
    }
    for (size_t n = MarkAtEnd(result); n > 0; n = MarkAtEnd(result)) {
        result.erase(result.size() - n);
    }
    
    for (size_t i = 0; i < result.size(); ++i) {
        unsigned char c = result[i];
        unsigned char next = i + 1 < result.size() ? result[i + 1] : 0;
        if (c < 0x80) {
            result[i] = static_cast<char>(std::tolower(c));
        } else if (c == 0xD0 && next >= 0x90 && next <= 0x9F) {
            result[i + 1] = static_cast<char>(next + 0x20);
        } else if (c == 0xD0 && next >= 0xA0 && next <= 0xAF) {
            result[i] = static_cast<char>(0xD1);
            result[i + 1] = static_cast<char>(next - 0x20);
        } else if (c == 0xD0 && next == 0x81) {
            result[i] = static_cast<char>(0xD1);
            result[i + 1] = static_cast<char>(0x91);
        }
    }
    return result;
}

void BuildIndex(const Layout& layout, Index& index) {
    for (size_t i = 0; i < layout.words.GetLength(); ++i) {
        std::string word = NormalizeWord(layout.words[i]);
        if (word.empty()) {
            continue;
        }
        int page = layout.wordPages[i];
        if (!index.ContainsKey(word)) {
            Pages pages = std::make_shared<DynamicArray<int>>();
            pages->Append(page);
            index.Add(word, pages);
            continue;
        }
        const Pages& pages = index.Get(word);
        if (pages->Last() != page) {
            pages->Append(page);
        }
    }
}

DynamicArray<std::string> SortedWords(const IEnumerable<std::string>& keys) {
    DynamicArray<std::string> words;
    bool sorted = true;
    auto enumerator = keys.GetEnumerator();
    while (enumerator->MoveNext()) {
        const std::string& word = enumerator->GetCurrent();
        if (!words.IsEmpty() && !(words.Last() < word)) {
            sorted = false;
        }
        words.Append(word);
    }
    if (!sorted) {
        std::sort(&words[0], &words[0] + words.GetLength());
    }
    return words;
}

std::string PagesText(const DynamicArray<int>& pages) {
    std::string result;
    for (size_t i = 0; i < pages.GetLength(); ++i) {
        result += (i == 0 ? "" : ", ") + std::to_string(pages[i]);
    }
    return result;
}
