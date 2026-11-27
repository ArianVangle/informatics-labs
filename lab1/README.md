# Лабораторная работа №1. Сбалансированное дерево поиска (AVL)

Шаблонное AVL-дерево `BinaryTree<TKey, TValue>`: без значений (`TValue = Empty`) это множество `Set<T>`, со значениями — словарь `Dictionary<TKey, TValue>`. Дизайн решения в [DESIGN.md](DESIGN.md).

## Выбранные составляющие

| № | Составляющая | Рейтинг | Где |
|---|---|---|---|
| 1 | Бинарное дерево поиска: вставка, поиск, удаление | 5 | `Insert`, `Contains`, `Remove` |
| 1.1 | Балансировка | 2 | `Rebalance`, `RotateLeft`, `RotateRight` |
| 1.2 | `map`, `reduce`, `where` | 3 | `Map`, `Reduce`, `Where` |
| 1.4.1 | Сохранение в строку по фиксированному обходу | 1 | `ToString()` |
| 1.4.2 | Сохранение по строке форматирования | 3 | `ToString(format)` |
| 1.5.1 | Чтение из строки по фиксированному обходу | 1 | `FromString(text)` |
| 1.5.2 | Чтение по строке форматирования | 4 | `FromString(text, format)` |
| 1.6 | Извлечение поддерева по заданному корню | 2 | `Subtree` |
| 1.7 | Поиск на вхождение поддерева | 3 | `ContainsSubtree` |
| 7.1 | `ICollection` | 2 | `GetCount`, `Contains`, `Get(index)` |
| 7.2 | `IEnumerable`, перечислитель дерева в любом из шести порядков | 3 | `GetEnumerator(format)`, `TreeEnumerator` |
| 7.3 | Перегрузка операторов | 2 | `==`, `!=`, `+`, `<<` |
| | **Итого** | **31** | минимум 25 |

## Сборка и запуск

Нужны `g++` с C++20, `make`, Python 3 с `matplotlib`. Команды выполняются из папки `lab1`.

```
make                               # сборка build/app
./build/app                        # меню
./build/app tests                  # тесты (или make test)
./build/app benchmark [quick|huge] # замеры (или make benchmark)
make sanitize                      # тесты под AddressSanitizer и UBSan
python3 scripts/plot.py            # график по results/results.csv
```

## Структура

```
src/collections/   BinaryTree.hpp     — дерево BinaryTree<TKey, TValue>, множество Set<T>
                   Dictionary.hpp     — словарь: дерево со значениями + IDictionary
                   TreeNode.hpp       — узел: ключ, значение, потомки, высота, размер
                   TreeEnumerator.hpp — перечислитель в любом порядке
src/interfaces/    ICollection.hpp, IEnumerator.hpp, IEnumerable.hpp, IDictionary.hpp;
                   Interfaces.hpp подключает все
src/string/        TraversalFormat.hpp/.cpp — строка форматирования
                   TreeText.hpp       — запись в строку и чтение
                   TreeDrawing.hpp    — рисунок дерева для меню
src/base/          DynamicArray.hpp   — динамический массив на std::unique_ptr<T[]>
src/benchmark/     Benchmark.hpp/.cpp — замеры
src/ui/            Ui, Demo, Person, Console (рамки и цвета)
src/main.cpp
tests/             тесты по блокам
scripts/           plot.py
results/           results.csv, time.png
```

`#include` записаны путем от папки самого файла, например `#include "../base/DynamicArray.hpp"`. Умные указатели — стандартные `std::unique_ptr`.

## Типы элементов

| Тип | Где хранится |
|---|---|
| целые, вещественные числа, строки | ключи `Set<T>` и `Dictionary` — порядок по `operator<` |
| комплексные числа, функции, студенты, преподаватели | значения `Dictionary<TKey, TValue>` — по ключу с порядком (студенты — по номеру зачётки) |

## Множество и словарь

```cpp
Set<int> set;                                     // = BinaryTree<int>
set.Insert(3); set.Insert(1); set.Insert(2);

Dictionary<int, int> squares(set, [](int x) { return x * x; });
squares.Get(3);                                   // 9
Set<int> keys = squares.Keys();                   // снова {1, 2, 3}

auto it = squares.GetEnumerator("{К}(Л)[П]");     // прямой обход
while (it->MoveNext()) { it->GetCurrent(); it->GetValue(); }
```

## Замеры

Для каждого N генерируются N случайных ключей (фиксированный seed), замеряются вставка всех ключей, поиск каждого и удаление каждого. Для сравнения то же выполняется на `std::set`. N: 1, 2, 5 × 10⁴ … 10⁷; до 10⁶ — лучший из трёх раундов. Режим `huge` — до 10⁸ (около 6 ГБ памяти).

Полный запуск до 10⁷, `g++ -std=c++20 -O2`:

![Время вставки, поиска и удаления](results/time.png)

Время на все N операций, мс:

| N | вставка AVL | вставка `std::set` | поиск AVL | поиск `std::set` | удаление AVL | удаление `std::set` | высота AVL |
|---|---|---|---|---|---|---|---|
| 10⁴ | 1,4 | 0,8 | 0,7 | 0,7 | 1,4 | 1,0 | 16 |
| 10⁵ | 17,8 | 9,8 | 11,1 | 12,8 | 19,1 | 15,0 | 20 |
| 10⁶ | 461 | 233 | 333 | 494 | 676 | 384 | 24 |
| 10⁷ | 11 659 | 6 775 | 8 675 | 10 511 | 12 387 | 11 648 | 28 |

Выводы:

- рост времени соответствует O(log N) на операцию;
- высота AVL — 28 на 10⁷ элементов, меньше границы 1,44·log₂N ≈ 33;
- поиск у AVL быстрее `std::set` на 13–45 % при N ≥ 10⁵: AVL сбалансировано строже, дерево ниже;
- вставка медленнее в 1,7–2 раза, удаление — в 1,1–1,8 раза: больше поворотов и пересчёт высоты и размера в каждом узле пути;
- время одной вставки растёт с ~140 до ~1170 нс быстрее, чем log N: большое дерево не помещается в кэш процессора.

## Ограничения

- Ключи уникальны.
- Перечислитель недействителен после изменения дерева.
- Элемент в строке не должен содержать закрывающую скобку корня выбранного формата.
- В строку записываются только ключи; значения словаря (в том числе функции) не записываются.
- `==` сравнивает множества ключей.
