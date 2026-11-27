#include "Benchmark.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>

namespace {

using Clock = std::chrono::steady_clock;

double Since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

template <typename TIndex>
Timing Measure(const Layout& layout) {
    DynamicArray<std::string> keys;
    for (size_t i = 0; i < layout.words.GetLength(); ++i) {
        std::string key = NormalizeWord(layout.words[i]);
        if (!key.empty()) {
            keys.Append(key);
        }
    }
    TIndex index;
    Timing timing;

    auto start = Clock::now();
    BuildIndex(layout, index);
    timing.buildMs = Since(start);

    start = Clock::now();
    size_t found = 0;
    for (size_t i = 0; i < keys.GetLength(); ++i) {
        found += index.ContainsKey(keys[i]) ? 1 : 0;
    }
    timing.searchMs = Since(start);

    start = Clock::now();
    DynamicArray<std::string> sorted = SortedWords(index);
    timing.sortMs = Since(start);

    if (found != keys.GetLength() || sorted.GetLength() != index.GetCount()) {
        std::cerr << "ошибка замера\n";
    }
    return timing;
}

}

DynamicArray<std::string> GenerateWords(size_t count, size_t vocabulary, size_t minLength,
                                        size_t maxLength, unsigned seed) {
    std::mt19937 random(seed);
    std::uniform_int_distribution<size_t> length(minLength, maxLength);
    std::uniform_int_distribution<int> letter('a', 'z');
    DynamicArray<std::string> dictionary;
    for (size_t i = 0; i < vocabulary; ++i) {
        std::string word;
        for (size_t n = length(random); n > 0; --n) {
            word += static_cast<char>(letter(random));
        }
        dictionary.Append(word);
    }
    std::uniform_int_distribution<size_t> pick(0, vocabulary - 1);
    DynamicArray<std::string> words;
    for (size_t i = 0; i < count; ++i) {
        words.Append(dictionary[pick(random)]);
    }
    return words;
}

std::string JoinWords(const DynamicArray<std::string>& words, size_t perLine) {
    std::string text;
    for (size_t i = 0; i < words.GetLength(); ++i) {
        text += words[i];
        text += (i + 1) % perLine == 0 ? '\n' : ' ';
    }
    return text;
}

Timing MeasureTree(const Layout& layout) { return Measure<TreeIndex>(layout); }

Timing MeasureHash(const Layout& layout) { return Measure<HashIndex>(layout); }

bool RunBenchmark(bool quick, std::ostream& out) {
    const size_t sizes[] = {1000,   2000,   5000,    10000,   20000,   50000,
                            100000, 200000, 500000, 1000000, 2000000, 5000000};
    const char* orders[] = {"sorted", "reverse", "random"};
    const size_t limit = quick ? 100000 : 5000000;

    std::ofstream csv("results/results.csv");
    if (!csv) {
        out << "не удалось открыть results/results.csv, запускайте из папки lab2\n";
        return false;
    }
    csv << "structure,order,n,build_ms,search_ms,sort_ms\n";
    out << std::fixed << std::setprecision(2);
    out << "структура, порядок, N, построение мс, поиск мс, по алфавиту мс\n";
    for (size_t n : sizes) {
        if (n > limit) {
            break;
        }
        for (int order = 0; order < 3; ++order) {
            DynamicArray<std::string> words = GenerateWords(n, std::max<size_t>(n / 5, 10), 2, 10, 42);
            if (order < 2) {
                std::sort(&words[0], &words[0] + n);
            }
            if (order == 1) {
                std::reverse(&words[0], &words[0] + n);
            }
            Layout layout = MakeLayout(JoinWords(words, 12), 2000, 80);
            for (bool tree : {true, false}) {
                Timing t = tree ? MeasureTree(layout) : MeasureHash(layout);
                const char* name = tree ? "AVL" : "hash";
                csv << name << ',' << orders[order] << ',' << n << ',' << t.buildMs << ','
                    << t.searchMs << ',' << t.sortMs << '\n';
                out << name << ", " << orders[order] << ", " << n << ", " << t.buildMs << ", "
                    << t.searchMs << ", " << t.sortMs << std::endl;
            }
        }
    }
    out << "результаты сохранены в results/results.csv\n";
    return true;
}
