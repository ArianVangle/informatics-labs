#include <string>

#include "../src/text/TextLayout.hpp"
#include "Tests.hpp"

namespace {

void TestEmptyText() {
    Layout layout = MakeLayout("", 100, 10);
    assert(layout.pageCount == 0 && layout.words.IsEmpty());
    assert(MakeLayout("   \n\n", 100, 10).pageCount == 0);
}

void TestBadSizes() {
    assert(Throws([] { MakeLayout("a", 0, 10); }));
    assert(Throws([] { MakeLayout("a", 1, 10); }));
    assert(Throws([] { MakeLayout("a", 10, 0); }));
}

void TestLines() {
    Layout layout = MakeLayout("aaa bbb ccc\nd", 100, 7);
    assert(layout.lines.GetLength() == 3);
    assert(layout.lines[0] == "aaa bbb");
    assert(layout.lines[1] == "ccc");
    assert(layout.lines[2] == "d");
}

void TestCapacity() {
    assert(PageCapacity(1, 100) == 50);
    assert(PageCapacity(2, 100) == 100);
    assert(PageCapacity(10, 100) == 75);
    assert(PageCapacity(20, 100) == 75);
    assert(PageCapacity(11, 100) == 100);
}

void TestPages() {
    Layout layout = MakeLayout("aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa aaaaa", 20, 5);
    int expected[] = {1, 1, 2, 2, 2, 2, 3, 3, 3, 3};
    assert(layout.pageCount == 3);
    for (int i = 0; i < 10; ++i) {
        assert(layout.wordPages[i] == expected[i]);
    }
}

void TestTenthPage() {
    std::string text;
    for (int i = 0; i < 2 + 8 * 4 + 3 + 1; ++i) {
        text += "a\n";
    }
    Layout layout = MakeLayout(text, 4, 1);
    assert(layout.linePages[2 + 8 * 4] == 10);
    assert(layout.linePages[2 + 8 * 4 + 2] == 10);
    assert(layout.linePages[2 + 8 * 4 + 3] == 11);
}

void TestLongWord() {
    Layout layout = MakeLayout("ab abcdefgh c", 6, 3);
    assert(layout.lines.GetLength() == 5);
    assert(layout.lines[1] == "abc" && layout.lines[2] == "def" && layout.lines[3] == "gh");
    assert(layout.linePages[1] == 2 && layout.linePages[2] == 2 && layout.linePages[3] == 3);
    assert(layout.words.GetLength() == 4);
    assert(layout.words[0] == "ab" && layout.wordPages[0] == 1);
    assert(layout.words[1] == "abcdefgh" && layout.wordPages[1] == 2);
    assert(layout.words[2] == "abcdefgh" && layout.wordPages[2] == 3);
    assert(layout.words[3] == "c" && layout.wordPages[3] == 3);
}

void TestLongWordOnOnePage() {
    Layout layout = MakeLayout("абвгдежз", 100, 3);
    assert(layout.lines.GetLength() == 3 && layout.lines[0] == "абв" && layout.lines[2] == "жз");
    assert(layout.words.GetLength() == 1 && layout.words[0] == "абвгдежз");
}

void TestLineNotWiderThanPage() {
    Layout layout = MakeLayout("abcdefgh", 4, 100);
    assert(layout.lines.GetLength() == 4 && layout.lines[0] == "ab");
    for (size_t i = 0; i < layout.lines.GetLength(); ++i) {
        assert(TextLength(layout.lines[i]) <= PageCapacity(layout.linePages[i], 4));
    }
}

void TestUtf8Length() {
    assert(TextLength("слово") == 5);
    assert(MakeLayout("дом кот", 100, 7).lines.GetLength() == 1);
}

}

void RunLayoutTests() {
    std::cout << "Разбиение на строки и страницы\n";
    RunTest("пустой текст", TestEmptyText);
    RunTest("неверные размеры — исключение", TestBadSizes);
    RunTest("строки по ширине, перевод строки", TestLines);
    RunTest("вместимость: 1/2, 3/4, полная", TestCapacity);
    RunTest("строка переносится на следующую страницу целиком", TestPages);
    RunTest("десятая страница вмещает 3/4", TestTenthPage);
    RunTest("длинное слово делится на части по страницам", TestLongWord);
    RunTest("части слова на одной странице — одно слово", TestLongWordOnOnePage);
    RunTest("строка не шире половины страницы", TestLineNotWiderThanPage);
    RunTest("длина в символах UTF-8", TestUtf8Length);
}
