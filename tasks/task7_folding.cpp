#include "../tasks.h"
#include "../common.h"
#include "task6_hash.h"
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

void runHashFolding() {
    cout << "Введите целый ключ: ";
    int64_t key = readNum();
    uint64_t rest = magnitude(key);
    vector<uint64_t> parts;
    do {
        parts.push_back(rest % 1000);
        rest /= 1000;
    } while (rest > 0);
    reverse(parts.begin(), parts.end());

    cout << "Части: ";
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) cout << " + ";
        cout << parts[i];
    }
    cout << " = " << fold(key) << '\n';
    cout << "Индекс корзины: " << fold(key) % 1009 << '\n';

    // В хеш-таблицах ключи и значения строковые.
    string textKey = to_string(key);
    string textValue = to_string(fold(key) % 1009);
    string foundValue;
    Cuckoo cuckoo(1009);
    cuckoo.set(textKey, textValue);
    if (cuckoo.get(textKey, foundValue))
        cout << "Поиск в кукушке: TRUE, значение " << foundValue << '\n';
    else
        cout << "Поиск в кукушке: FALSE\n";

    ChainTable chain(1009);
    chain.set(textKey, textValue);
    if (chain.get(textKey, foundValue))
        cout << "Поиск в цепочках: TRUE, значение " << foundValue << '\n';
    else
        cout << "Поиск в цепочках: FALSE\n";
}
