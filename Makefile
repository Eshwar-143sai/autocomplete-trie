CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

autocomplete: src/main.cpp src/trie.hpp src/utils.hpp src/tests.hpp src/benchmark.hpp
	$(CXX) $(CXXFLAGS) -o autocomplete src/main.cpp

test: autocomplete
	./autocomplete --test

bench: autocomplete
	./autocomplete --bench

clean:
	rm -f autocomplete
