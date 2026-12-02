#include "task6_hash.h"
#include "../tasks.h"
#include "../common.h"
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

using namespace std;

uint64_t magnitude(int64_t number) {
    if (number >= 0) return static_cast<uint64_t>(number);
    return static_cast<uint64_t>(-(number + 1)) + 1;
}

uint64_t fold(int64_t number) {
    uint64_t rest = magnitude(number);
    uint64_t sum = 0;
    do {
        sum += rest % 1000;
        rest /= 1000;
    } while (rest > 0);
    return sum;
}

// Для числовой строки используем прежнюю свёртку, чтобы пример задания №7
// давал тот же индекс. Для остальных строк суммируем группы по три байта.
uint64_t foldString(const string& key) {
    int64_t number;
    if (parseInt64(key, number)) return fold(number);

    uint64_t sum = 0;
    for (size_t i = 0; i < key.size(); i += 3) {
        uint64_t part = 0;
        for (size_t j = i; j < key.size() && j < i + 3; ++j)
            part = part * 257 + static_cast<unsigned char>(key[j]) + 1;
        sum += part;
    }
    return sum;
}

// Структура цепочки основана на односвязном списке из ЛР №1.
ChainTable::ChainTable(int size)
    : buckets(new Node*[size]{}), capacity(size) {}

ChainTable::~ChainTable() {
    for (int i = 0; i < capacity; ++i) {
        Node* current = buckets[i];
        while (current != nullptr) {
            Node* next = current->next;
            delete current;
            current = next;
        }
    }
    delete[] buckets;
}

void ChainTable::set(const string& key, const string& value) {
    int index = static_cast<int>(foldString(key) % capacity);
    for (Node* current = buckets[index]; current != nullptr;
         current = current->next) {
        ++comparisons;
        if (current->data.key == key) {
            current->data.value = value;
            return;
        }
    }
    if (buckets[index] != nullptr) ++collisions;
    buckets[index] = new Node({key, value}, buckets[index]);
}

bool ChainTable::get(const string& key, string& value) const {
    int index = static_cast<int>(foldString(key) % capacity);
    for (Node* current = buckets[index]; current != nullptr;
         current = current->next) {
        if (current->data.key == key) {
            value = current->data.value;
            return true;
        }
    }
    return false;
}

Cuckoo::Cuckoo(size_t capacity)
    : first(max<size_t>(3, capacity)), second(max<size_t>(3, capacity)) {}

size_t Cuckoo::hash1(const string& key) const {
    return foldString(key) % first.size();
}

size_t Cuckoo::hash2(const string& key) const {
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned char ch : key) {
        hash ^= ch;
        hash *= 1099511628211ULL;
    }
    return hash % second.size();
}

bool Cuckoo::get(const string& key, string& value) const {
    const Cell& a = first[hash1(key)];
    const Cell& b = second[hash2(key)];
    if (a.used && a.data.key == key) {
        value = a.data.value;
        return true;
    }
    if (b.used && b.data.key == key) {
        value = b.data.value;
        return true;
    }
    return false;
}

bool Cuckoo::place(KeyValue item) {
    bool useFirst = true;
    for (size_t attempt = 0; attempt < 2 * first.size(); ++attempt) {
        Cell& cell = useFirst ? first[hash1(item.key)] : second[hash2(item.key)];
        if (!cell.used) {
            cell.data = std::move(item);
            cell.used = true;
            return true;
        }
        if (cell.data.key == item.key) {
            cell.data.value = item.value;
            return true;
        }
        swap(item, cell.data); // Вытесняем всю пару "ключ-значение".
        ++displacements;
        useFirst = !useFirst;
    }
    return false;
}

void Cuckoo::rebuild() {
    size_t nextSize = first.size() * 2 + 1;
    while (true) {
        if (nextSize > 2'000'001)
            throw runtime_error("Не удалось перестроить хеш-таблицу");
        ++rebuilds;
        first.assign(nextSize, {});
        second.assign(nextSize, {});
        bool success = true;
        for (const KeyValue& item : entries) {
            if (!place(item)) {
                success = false;
                break;
            }
        }
        if (success) return;
        nextSize = nextSize * 2 + 1;
    }
}

void Cuckoo::set(const string& key, const string& value) {
    Cell& a = first[hash1(key)];
    Cell& b = second[hash2(key)];
    if ((a.used && a.data.key == key) || (b.used && b.data.key == key)) {
        Cell& found = (a.used && a.data.key == key) ? a : b;
        found.data.value = value;
        for (KeyValue& item : entries) {
            if (item.key == key) {
                item.value = value;
                break;
            }
        }
        return;
    }
    KeyValue item{key, value};
    entries.push_back(item);
    if (!place(item)) rebuild();
}

// Разбиваем строку на слова, поддерживая значения в двойных кавычках.
// Например: student "Михаил Калинович" role admin.
static vector<string> parseTokens(const string& line) {
    istringstream input(line);
    vector<string> result;
    string token;
    while (input >> quoted(token)) result.push_back(token);
    return result;
}

void runHashTable() {
    cout << "Размер таблицы: ";
    int64_t size = readNum();
    if (size < 3 || size > 100000) {
        cout << "Неверный размер\n";
        return;
    }
    cout << "Пары ключ значение через пробел (строки; пробелы в кавычках): ";
    vector<string> input = parseTokens(readLine());
    if (input.empty() || input.size() % 2 != 0) {
        cout << "Ожидались пары: ключ значение\n";
        return;
    }
    vector<KeyValue> items;
    for (size_t i = 0; i < input.size(); i += 2)
        items.push_back({input[i], input[i + 1]});

    ChainTable chain(static_cast<int>(size));
    Cuckoo cuckoo(static_cast<size_t>(size));

    auto started = chrono::steady_clock::now();
    for (const KeyValue& item : items) chain.set(item.key, item.value);
    auto chainTime = chrono::duration_cast<chrono::nanoseconds>(
        chrono::steady_clock::now() - started).count();

    try {
        started = chrono::steady_clock::now();
        for (const KeyValue& item : items) cuckoo.set(item.key, item.value);
    } catch (const exception& error) {
        cout << "Ошибка хеширования: " << error.what() << '\n';
        return;
    }
    auto cuckooTime = chrono::duration_cast<chrono::nanoseconds>(
        chrono::steady_clock::now() - started).count();

    cout << "Цепочки: сравнений " << chain.comparisons
         << ", коллизий " << chain.collisions
         << ", время " << chainTime << " нс\n";
    cout << "Кукушка: вытеснений " << cuckoo.displacements
         << ", перестроений " << cuckoo.rebuilds
         << ", время " << cuckooTime << " нс\n";

    unordered_map<string, string> expected;
    for (const KeyValue& item : items) expected[item.key] = item.value;
    bool correct = true;
    for (const auto& pair : expected) {
        string chainValue, cuckooValue;
        bool inChain = chain.get(pair.first, chainValue);
        bool inCuckoo = cuckoo.get(pair.first, cuckooValue);
        if (!inChain || !inCuckoo ||
            chainValue != pair.second || cuckooValue != pair.second) {
            cout << "ОШИБКА поиска: " << pair.first << '\n';
            correct = false;
        }
    }
    if (!correct) return;

    unordered_set<string> displayedKeys;
    int displayed = 0;
    for (const KeyValue& item : items) {
        if (!displayedKeys.insert(item.key).second) continue;
        string value;
        chain.get(item.key, value);
        cout << "Поиск ключа " << quoted(item.key)
             << ": значение " << quoted(value) << " (обе таблицы)\n";
        if (++displayed == 3) break;
    }
    cout << "Проверка строковых пар ключ-значение: OK\n";
}
