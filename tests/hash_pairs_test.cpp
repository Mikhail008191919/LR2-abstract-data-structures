#include "../tasks/task6_hash.h"
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_map>

int main() {
    ChainTable chain(3);
    Cuckoo cuckoo(3);
    std::unordered_map<std::string, std::string> expected;

    for (int i = 0; i < 75; ++i) {
        std::string key = "user_" + std::to_string(i);
        std::string value = "value_" + std::to_string(i * 17 - 200);
        chain.set(key, value);
        cuckoo.set(key, value);
        expected[key] = value;
    }
    for (const auto& item : std::unordered_map<std::string, std::string>{
             {"student", "Михаил Калинович"},
             {"role", "admin"},
             {"1", "one"}, {"1009", "thousand"},
             {"", "empty key"},
             {"русский ключ", "строковое значение"}}) {
        chain.set(item.first, item.second);
        cuckoo.set(item.first, item.second);
        expected[item.first] = item.second;
    }
    for (const auto& item : expected) {
        std::string left, right;
        assert(chain.get(item.first, left) && left == item.second);
        assert(cuckoo.get(item.first, right) && right == item.second);
    }

    chain.set("student", "Иван Петров");
    cuckoo.set("student", "Иван Петров");
    std::string value = "unchanged";
    assert(chain.get("student", value) && value == "Иван Петров");
    assert(cuckoo.get("student", value) && value == "Иван Петров");

    assert(!chain.get("key-not-present", value) && value == "Иван Петров");
    assert(!cuckoo.get("key-not-present", value) && value == "Иван Петров");

    std::cout << "OK: строковые пары, поиск значений, обновление, коллизии и перестроение\n";
}
