CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -DTICTACTOE_HEADLESS -I../include

BUILD_DIR := build

CORE_SRCS := \
	../src/components/Board.cpp \
	../src/components/Cell.cpp \
	../src/components/Player.cpp \
	../src/helpers/ArgumentsParser.cpp \
	../src/helpers/BoardRowIterator.cpp \
	../src/helpers/IBoardIterator.cpp \
	../src/helpers/Utils.cpp \
	../src/strategies/HumanStrategy.cpp \
	../src/strategies/NaiveStrategy.cpp \
	../src/strategies/UnbeatableStrategy.cpp \
	../src/views/ConsoleView.cpp \
	../src/views/IView.cpp \
	../src/GameController.cpp

BENCH_BIN := $(BUILD_DIR)/perf_bench
TEST_BIN := $(BUILD_DIR)/headless_tests

.PHONY: all test bench clean

all: $(TEST_BIN) $(BENCH_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BENCH_BIN): perf_bench.cpp $(CORE_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) perf_bench.cpp $(CORE_SRCS) -o $@

$(TEST_BIN): ../tests/main_tests.cpp $(CORE_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) ../tests/main_tests.cpp $(CORE_SRCS) -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

bench: $(BENCH_BIN)
	./run_bench.sh

clean:
	rm -rf $(BUILD_DIR)
