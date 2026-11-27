#include "Ui.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "../../../lab1/src/ui/Console.hpp"

#include "../index/AlphabeticIndex.hpp"
#include "../benchmark/Benchmark.hpp"
#include "../../tests/Tests.hpp"

namespace {

const size_t kShowLimit = 60;

struct State {
    std::string text;
    size_t pageSize = 400;
    size_t lineWidth = 60;
    bool useTree = true;
    Layout layout;
    TreeIndex tree;
    HashIndex hash;

    Index& Current() { return useTree ? static_cast<Index&>(tree) : hash; }

    const IEnumerable<std::string>& Keys() const {
        return useTree ? static_cast<const IEnumerable<std::string>&>(tree) : hash;
    }
};

bool inputClosed = false;

bool ReadLine(const std::string& prompt, std::string& line) {
    std::cout << "  " << Paint("▸ " + prompt, Color::kCyan);
    if (!std::getline(std::cin, line)) {
        inputClosed = true;
        line.clear();
        return false;
    }
    return true;
}

bool ReadSize(const std::string& prompt, size_t fallback, size_t& value) {
    std::string line;
    if (!ReadLine(prompt + " [" + std::to_string(fallback) + "]: ", line)) {
        return false;
    }
    if (line.empty()) {
        value = fallback;
        return true;
    }
    std::istringstream in(line);
    long long number = 0;
    if (!(in >> number) || !(in >> std::ws).eof() || number <= 0) {
        SayError("ожидалось целое число больше нуля, а введено «" + line + "»");
        return false;
    }
    value = static_cast<size_t>(number);
    return true;
}

void Rebuild(State& state) {
    state.layout = MakeLayout(state.text, state.pageSize, state.lineWidth);
    state.tree = TreeIndex();
    state.hash = HashIndex();
    BuildIndex(state.layout, state.Current());
}

void ScreenEnter(State& state) {
    DrawWindow("Ввод текста");
    SayNote("вводите текст; пустая строка — конец ввода");
    std::string text;
    std::string line;
    while (ReadLine("", line) && !line.empty()) {
        text += line + "\n";
    }
    state.text = text;
    Rebuild(state);
    SayGood("текст введен");
}

void ScreenLoad(State& state) {
    DrawWindow("Загрузка текста");
    std::string path;
    if (!ReadLine("путь к файлу: ", path)) {
        return;
    }
    std::ifstream file(path);
    if (!file) {
        SayError("не удалось открыть «" + path + "»");
        return;
    }
    std::ostringstream content;
    content << file.rdbuf();
    state.text = content.str();
    Rebuild(state);
    SayGood("текст загружен");
}

void ScreenGenerate(State& state) {
    DrawWindow("Генерация текста");
    size_t count, vocabulary, minLength, maxLength, seed;
    if (!ReadSize("число слов", 300, count) || !ReadSize("размер словаря", 60, vocabulary) ||
        !ReadSize("мин. длина слова", 2, minLength) ||
        !ReadSize("макс. длина слова", 8, maxLength) || !ReadSize("seed", 1, seed)) {
        return;
    }
    if (minLength > maxLength) {
        SayError("минимальная длина больше максимальной");
        return;
    }
    DynamicArray<std::string> words =
        GenerateWords(count, vocabulary, minLength, maxLength, static_cast<unsigned>(seed));
    state.text = JoinWords(words, 12);
    Rebuild(state);
    SayGood("текст сгенерирован");
}

void ScreenPage(State& state) {
    DrawWindow("Размер страницы и строки");
    size_t pageSize, lineWidth;
    if (ReadSize("размер страницы в символах", state.pageSize, pageSize) &&
        ReadSize("ширина строки в символах", state.lineWidth, lineWidth)) {
        if (pageSize < 2) {
            SayError("размер страницы должен быть не меньше 2");
            return;
        }
        state.pageSize = pageSize;
        state.lineWidth = lineWidth;
        Rebuild(state);
        SayGood("параметры заданы");
    }
}

void ScreenStructure(State& state) {
    DrawWindow("Структура указателя");
    std::string answer;
    if (!ReadLine("1 — AVL-дерево, 2 — хеш-таблица: ", answer)) {
        return;
    }
    if (answer != "1" && answer != "2") {
        SayError("нужно ввести 1 или 2");
        return;
    }
    state.useTree = answer == "1";
    Rebuild(state);
    SayGood(std::string("указатель построен: ") + (state.useTree ? "AVL-дерево" : "хеш-таблица"));
}

void ScreenText(const State& state) {
    DrawWindow("Исходный текст");
    std::istringstream lines(state.text);
    std::string line;
    for (size_t shown = 0; std::getline(lines, line); ++shown) {
        if (shown == kShowLimit) {
            SayNote("…");
            break;
        }
        Say(line);
    }
}

void ScreenPages(const State& state) {
    DrawWindow("Страницы");
    const Layout& layout = state.layout;
    int page = 0;
    for (size_t i = 0; i < layout.lines.GetLength() && i < kShowLimit; ++i) {
        if (layout.linePages[i] != page) {
            page = layout.linePages[i];
            SayHeader("страница " + std::to_string(page) + ", вмещает " +
                      std::to_string(PageCapacity(page, state.pageSize)) + " симв.");
        }
        Say(layout.lines[i]);
    }
    if (layout.lines.GetLength() > kShowLimit) {
        SayNote("…");
    }
    SayNote("всего страниц: " + std::to_string(layout.pageCount));
}

void ScreenIndex(State& state) {
    DrawWindow(std::string("Указатель · ") + (state.useTree ? "AVL-дерево" : "хеш-таблица"));
    DynamicArray<std::string> words = SortedWords(state.Keys());
    for (size_t i = 0; i < words.GetLength() && i < kShowLimit; ++i) {
        Say(Paint(PadRight(words[i], 16), Color::kBold) +
            PagesText(*state.Current().Get(words[i])));
    }
    if (words.GetLength() > kShowLimit) {
        SayNote("…");
    }
    SayNote("всего слов: " + std::to_string(words.GetLength()));
}

void ScreenFind(State& state) {
    DrawWindow("Поиск слова");
    std::string word;
    if (!ReadLine("слово: ", word)) {
        return;
    }
    word = NormalizeWord(word);
    if (state.Current().ContainsKey(word)) {
        SayGood(word + ": страницы " + PagesText(*state.Current().Get(word)));
    } else {
        SayError("слова «" + word + "» нет в тексте");
    }
}

void ScreenCompare(const State& state) {
    DrawWindow("Сравнение структур на текущем тексте");
    TreeIndex tree;
    HashIndex hash;
    BuildIndex(state.layout, tree);
    BuildIndex(state.layout, hash);
    DynamicArray<std::string> a = SortedWords(tree);
    DynamicArray<std::string> b = SortedWords(hash);
    bool same = a.GetLength() == b.GetLength();
    for (size_t i = 0; same && i < a.GetLength(); ++i) {
        same = a[i] == b[i] && PagesText(*tree.Get(a[i])) == PagesText(*hash.Get(b[i]));
    }
    if (same) {
        SayGood("указатели совпадают: " + std::to_string(a.GetLength()) + " слов");
    } else {
        SayError("указатели различаются");
    }
    Timing t = MeasureTree(state.layout);
    Timing h = MeasureHash(state.layout);
    SayHeader("время, мс: построение · поиск всех слов · вывод по алфавиту");
    Say("AVL-дерево:  " + std::to_string(t.buildMs) + " · " + std::to_string(t.searchMs) +
        " · " + std::to_string(t.sortMs));
    Say("хеш-таблица: " + std::to_string(h.buildMs) + " · " + std::to_string(h.searchMs) +
        " · " + std::to_string(h.sortMs));
}

void ScreenTests() {
    DrawWindow("Тесты");
    RunAllTests();
}

void ScreenBenchmark(bool quick) {
    DrawWindow(quick ? "Замеры (быстрые)" : "Замеры (полные, около двух минут)");
    if (RunBenchmark(quick, std::cout)) {
        SayGood("Готово");
    } else {
        SayError("Результаты не сохранены");
    }
}

std::string Section(const std::string& name) { return "  " + Paint(name, Color::kGreen); }

std::string Item(const std::string& key, const std::string& name,
                 const std::string& description) {
    return "   " + Paint(PadRight(key, 2), Color::kYellow) + "  " +
           Paint(PadRight(name, 16), Color::kBold) + Paint(description, Color::kDim);
}

DynamicArray<std::string> MenuLines(const State& state) {
    DynamicArray<std::string> lines;
    std::string status = "текст: " + std::to_string(state.layout.words.GetLength()) + " слов, " +
                         std::to_string(state.layout.pageCount) + " стр.; страница " +
                         std::to_string(state.pageSize) + ", строка " +
                         std::to_string(state.lineWidth) + "; " +
                         (state.useTree ? "AVL-дерево" : "хеш-таблица");
    lines.Append("");
    lines.Append("  " + Paint(status, Color::kDim));
    lines.Append("");
    lines.Append(Section("ТЕКСТ"));
    lines.Append(Item("1", "Ввести", "вручную, пустая строка — конец"));
    lines.Append(Item("2", "Загрузить", "из файла"));
    lines.Append(Item("3", "Сгенерировать", "число слов, словарь, длины, seed"));
    lines.Append(Item("4", "Страница", "размер страницы и ширина строки"));
    lines.Append("");
    lines.Append(Section("УКАЗАТЕЛЬ"));
    lines.Append(Item("5", "Структура", "AVL-дерево или хеш-таблица"));
    lines.Append(Item("6", "Текст", "исходный текст"));
    lines.Append(Item("7", "Страницы", "текст по строкам и страницам"));
    lines.Append(Item("8", "Указатель", "слова по алфавиту и страницы"));
    lines.Append(Item("9", "Найти", "страницы слова"));
    lines.Append("");
    lines.Append(Section("ПРОВЕРКИ"));
    lines.Append(Item("10", "Сравнить", "дерево и хеш-таблица на этом тексте"));
    lines.Append(Item("11", "Тесты", "все блоки"));
    lines.Append(Item("12", "Замеры", "быстрые, до 100 000 слов"));
    lines.Append(Item("13", "Замеры", "полные, до 5 000 000 слов"));
    lines.Append(Item("14", "Графики", "построить по results/results.csv"));
    lines.Append("");
    lines.Append(Item("0", "Выход", ""));
    return lines;
}

bool HandleChoice(const std::string& choice, State& state) {
    if (choice == "1") {
        ScreenEnter(state);
    } else if (choice == "2") {
        ScreenLoad(state);
    } else if (choice == "3") {
        ScreenGenerate(state);
    } else if (choice == "4") {
        ScreenPage(state);
    } else if (choice == "5") {
        ScreenStructure(state);
    } else if (choice == "6") {
        ScreenText(state);
    } else if (choice == "7") {
        ScreenPages(state);
    } else if (choice == "8") {
        ScreenIndex(state);
    } else if (choice == "9") {
        ScreenFind(state);
    } else if (choice == "10") {
        ScreenCompare(state);
    } else if (choice == "11") {
        ScreenTests();
    } else if (choice == "12") {
        ScreenBenchmark(true);
    } else if (choice == "13") {
        ScreenBenchmark(false);
    } else if (choice == "14") {
        RunCommand("Графики", "python3 scripts/plot.py");
        return true;
    } else {
        return false;
    }
    if (!inputClosed) {
        Pause();
    }
    return true;
}

}

void RunUi() {
    State state;
    state.text = JoinWords(GenerateWords(300, 60, 2, 8, 1), 12);
    Rebuild(state);
    std::string hint;
    while (!inputClosed) {
        DrawBox("Алфавитный указатель · лабораторная работа №2", MenuLines(state));
        if (!hint.empty()) {
            std::cout << "  " << Paint(hint, Color::kRed) << "\n";
        }
        std::cout << "\n  " << Paint("▸ Ваш выбор: ", Color::kCyan);
        std::cout.flush();
        std::string choice;
        if (!std::getline(std::cin, choice) || choice == "0") {
            break;
        }
        try {
            hint = HandleChoice(choice, state) ? ""
                                               : "Нет пункта «" + choice + "», введите от 0 до 14";
        } catch (const std::exception& error) {
            SayError(error.what());
            Pause();
        }
    }
    ClearScreen();
    std::cout.flush();
}
