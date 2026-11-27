#include <string>

#include "../../lab1/src/collections/Dictionary.hpp"

#include "../src/collections/HashTable.hpp"
#include "Tests.hpp"

namespace {

template <typename TDictionary>
void CheckOperations() {
    TDictionary dictionary;
    IDictionary<std::string, int>& base = dictionary;
    base.Add("b", 2);
    base.Add("a", 1);
    base.Add("c", 3);
    assert(base.GetCount() == 3 && base.Get("a") == 1 && base.Get("c") == 3);
    assert(base.ContainsKey("b") && !base.ContainsKey("d"));
    base.Add("a", 10);
    assert(base.GetCount() == 3 && base.Get("a") == 10);
    base.Remove("b");
    assert(base.GetCount() == 2 && !base.ContainsKey("b"));
    assert(Throws([&] { base.Get("b"); }));
    assert(Throws([&] { base.Remove("b"); }));
}

void TestHashOperations() { CheckOperations<HashTable<std::string, int>>(); }

void TestTreeOperations() { CheckOperations<Dictionary<std::string, int>>(); }

void TestManyKeys() {
    HashTable<std::string, int> table;
    for (int i = 0; i < 2000; ++i) {
        table.Add(std::to_string((i * 37) % 2000), i);
    }
    assert(table.GetCount() == 2000);
    for (int i = 0; i < 2000; ++i) {
        assert(table.Get(std::to_string((i * 37) % 2000)) == i);
    }
    for (int i = 0; i < 2000; i += 2) {
        table.Remove(std::to_string(i));
    }
    assert(table.GetCount() == 1000);
    assert(!table.ContainsKey("10") && table.ContainsKey("11"));
}

void TestRehash() {
    HashTable<int, int> table(4);
    for (int i = 0; i < 1000; ++i) {
        table.Add(i, i * i);
        assert(table.GetCount() * 4 <= table.GetBucketCount() * 3);
    }
    assert(table.GetBucketCount() == 2048);
    for (int i = 0; i < 1000; ++i) {
        assert(table.Get(i) == i * i);
    }
}

void TestEnumerator() {
    HashTable<int, int> table;
    assert(!table.GetEnumerator()->MoveNext());
    for (int i = 0; i < 100; ++i) {
        table.Add(i, i * 2);
    }
    auto it = table.GetEnumerator();
    assert(Throws([&] { it->GetCurrent(); }));
    int count = 0;
    long sum = 0;
    while (it->MoveNext()) {
        ++count;
        sum += it->GetCurrent();
    }
    assert(count == 100 && sum == 4950);
    assert(Throws([&] { it->GetCurrent(); }));
    it->Reset();
    assert(it->MoveNext());
}

void TestShrink() {
    HashTable<int, int> table(8);
    for (int key = 0; key < 7; ++key) {
        table.Add(key, key * 10);
    }
    assert(table.GetBucketCount() == 16);

    table.Remove(0);
    table.Remove(1);
    assert(table.GetCount() == 5);
    assert(table.GetBucketCount() == 16);

    table.Remove(2);
    assert(table.GetCount() == 4);
    assert(table.GetBucketCount() == 8);
    for (int key = 3; key < 7; ++key) {
        assert(table.Get(key) == key * 10);
    }

    for (int key = 3; key < 7; ++key) {
        table.Remove(key);
    }
    assert(table.GetCount() == 0);
    assert(table.GetBucketCount() == 8);
}

}

void RunHashTableTests() {
    std::cout << "Хеш-таблица и словари\n";
    RunTest("хеш-таблица: операции IDictionary", TestHashOperations);
    RunTest("словарь на дереве из ЛР-1: те же операции", TestTreeOperations);
    RunTest("хеш-таблица: 2000 ключей", TestManyKeys);
    RunTest("перестройка при заполнении больше 0,75", TestRehash);
    RunTest("перечислитель хеш-таблицы", TestEnumerator);
    RunTest("сжатие хеш-таблицы после удаления", TestShrink);
}
