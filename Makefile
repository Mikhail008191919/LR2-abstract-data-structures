CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
SOURCES = main.cpp common.cpp $(wildcard structures/*.cpp) $(wildcard tasks/*.cpp)
HEADERS = $(wildcard *.h) $(wildcard structures/*.h) $(wildcard tasks/*.h)

all: lr2

lr2: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o lr2

test: lr2
	python3 tests/run_tests.py
	$(MAKE) test-hash

test-hash:
	$(CXX) $(CXXFLAGS) tests/hash_pairs_test.cpp tasks/task6_hash.cpp common.cpp -o tests/hash_pairs_test
	./tests/hash_pairs_test

clean:
	rm -f lr2 tests/hash_pairs_test

.PHONY: all test test-hash clean
