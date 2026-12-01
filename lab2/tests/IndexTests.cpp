#include <string>

#include "../src/index/AlphabeticIndex.hpp"
#include "../src/benchmark/Benchmark.hpp"
#include "Tests.hpp"

namespace {

template <typename TIndex>
void CheckSmallIndex() {
    Layout layout = MakeLayout("b\na\nb\nb\nc\nA,", 2, 1);
    TIndex index;
    BuildIndex(layout, index);
    DynamicArray<std::string> words = SortedWords(index);
    assert(words.GetLength() == 3);
    assert(words[0] == "a" && words[1] == "b" && words[2] == "c");
    assert(PagesText(*index.Get("a")) == "2, 4");
    assert(PagesText(*index.Get("b")) == "1, 2, 3");
    assert(PagesText(*index.Get("c")) == "3");
}

void TestTreeIndex() { CheckSmallIndex<TreeIndex>(); }

void TestHashIndex() { CheckSmallIndex<HashIndex>(); }

void TestLongWordIndex() {
    Layout layout = MakeLayout("«АБВГДЕЖ»", 4, 2);
    assert(layout.pageCount == 3);
    TreeIndex tree;
    HashIndex hash;
    for (Index* index : {static_cast<Index*>(&tree), static_cast<Index*>(&hash)}) {
        BuildIndex(layout, *index);
        assert(index->GetCount() == 1);
        assert(PagesText(*index->Get("абвгдеж")) == "1, 2, 3");
    }
}

void TestEmptyIndex() {
    TreeIndex tree;
    HashIndex hash;
    BuildIndex(MakeLayout("", 10, 5), tree);
    BuildIndex(MakeLayout("... —", 10, 5), hash);
    assert(tree.GetCount() == 0 && SortedWords(tree).IsEmpty());
    assert(hash.GetCount() == 0 && SortedWords(hash).IsEmpty());
}

void TestNormalize() {
    assert(NormalizeWord("Hello,") == "hello");
    assert(NormalizeWord("(Слово)") == "слово");
    assert(NormalizeWord("ЯБЛОКО!") == "яблоко");
    assert(NormalizeWord("Ёж") == "ёж");
    assert(NormalizeWord("...").empty());
    assert(NormalizeWord("«Кот»,") == "кот");
    assert(NormalizeWord("\"кот\"") == "кот");
    assert(NormalizeWord("—").empty());
}

void TestSameResult() {
    Layout layout = MakeLayout(JoinWords(GenerateWords(5000, 700, 2, 8, 7), 12), 300, 40);
    TreeIndex tree;
    HashIndex hash;
    BuildIndex(layout, tree);
    BuildIndex(layout, hash);
    DynamicArray<std::string> a = SortedWords(tree);
    DynamicArray<std::string> b = SortedWords(hash);
    assert(a.GetLength() == b.GetLength() && a.GetLength() == tree.GetCount());
    for (size_t i = 0; i < a.GetLength(); ++i) {
        assert(a[i] == b[i]);
        assert(PagesText(*tree.Get(a[i])) == PagesText(*hash.Get(a[i])));
        assert(i == 0 || a[i - 1] < a[i]);
    }
}

void TestTreeKeysAlreadySorted() {
    Layout layout = MakeLayout("в б а г", 100, 50);
    TreeIndex tree;
    BuildIndex(layout, tree);
    auto enumerator = tree.GetEnumerator();
    std::string previous;
    while (enumerator->MoveNext()) {
        assert(previous < enumerator->GetCurrent());
        previous = enumerator->GetCurrent();
    }
}

}

void RunIndexTests() {
    std::cout << "Алфавитный указатель\n";
    RunTest("AVL-дерево: страницы по возрастанию без повторов", TestTreeIndex);
    RunTest("хеш-таблица: страницы по возрастанию без повторов", TestHashIndex);
    RunTest("длинное слово: один ключ и все страницы", TestLongWordIndex);
    RunTest("пустой текст и знаки препинания", TestEmptyIndex);
    RunTest("нормализация слова", TestNormalize);
    RunTest("дерево и хеш-таблица дают один указатель", TestSameResult);
    RunTest("у дерева ключи уже по алфавиту", TestTreeKeysAlreadySorted);
}