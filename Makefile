CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude
BIN := search_indexer
SRC := src/main.cpp src/InvertedIndex.cpp

.PHONY: all clean run-benchmark

all: $(BIN)

$(BIN): $(SRC) include/InvertedIndex.h
	$(CXX) $(CXXFLAGS) $(SRC) -o $(BIN)

run-benchmark: $(BIN)
	./$(BIN) benchmark 10000

clean:
	rm -f $(BIN)
