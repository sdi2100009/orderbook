CXX      := g++-10
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

SRC := $(wildcard src/*.cpp)
HDR := $(wildcard include/orderbook/*.hpp)
BIN := build/ob

run: $(BIN)
	./$(BIN)

$(BIN): $(SRC) $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRC) -o $@

clean:
	rm -f $(BIN)

.PHONY: run clean
