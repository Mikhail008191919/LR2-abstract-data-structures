#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// Числовая свёртка применяется в задании №7.
uint64_t magnitude(int64_t number);
uint64_t fold(int64_t number);
// Для строк: свёртка байтов в группы по три.
uint64_t foldString(const std::string& key);

struct KeyValue {
    std::string key;
    std::string value;
};

// Разрешение коллизий цепочками; узел хранит ключ вместе со значением.
class ChainTable {
private:
    struct Node {
        KeyValue data;
        Node* next;
        Node(KeyValue item, Node* link) : data(std::move(item)), next(link) {}
    };
    Node** buckets;
    int capacity;

public:
    size_t comparisons = 0;
    size_t collisions = 0;

    explicit ChainTable(int size);
    ~ChainTable();
    ChainTable(const ChainTable&) = delete;
    ChainTable& operator=(const ChainTable&) = delete;

    void set(const std::string& key, const std::string& value);
    bool get(const std::string& key, std::string& value) const;
};

// Cuckoo hashing: две возможные позиции для каждой строки-ключа.
class Cuckoo {
private:
    struct Cell {
        KeyValue data;
        bool used = false;
    };

    std::vector<Cell> first;
    std::vector<Cell> second;
    std::vector<KeyValue> entries;

    size_t hash1(const std::string& key) const;
    size_t hash2(const std::string& key) const;
    bool place(KeyValue item);
    void rebuild();

public:
    size_t displacements = 0;
    size_t rebuilds = 0;

    explicit Cuckoo(size_t capacity);
    void set(const std::string& key, const std::string& value);
    bool get(const std::string& key, std::string& value) const;
};
