CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -DTICTACTOE_HEADLESS -I../include
ASAN_CXXFLAGS := -std=c++17 -O1 -g -Wall -Wextra -fno-omit-frame-pointer -fsanitize=address,leak -DTICTACTOE_HEADLESS -DTICTACTOE_NO_CUSTOM_ALLOC -I../include

BUILD_DIR := build
ASAN_BUILD_DIR := build_asan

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
ASAN_TEST_BIN := $(ASAN_BUILD_DIR)/headless_tests

.PHONY: all test bench check-board-leaks check-leaks test-board-asan test-asan clean

all: $(TEST_BIN) $(BENCH_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(ASAN_BUILD_DIR):
	mkdir -p $(ASAN_BUILD_DIR)

$(BENCH_BIN): perf_bench.cpp $(CORE_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) perf_bench.cpp $(CORE_SRCS) -o $@

$(TEST_BIN): ../tests/main_tests.cpp $(CORE_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) ../tests/main_tests.cpp $(CORE_SRCS) -o $@

$(ASAN_TEST_BIN): ../tests/main_tests.cpp $(CORE_SRCS) | $(ASAN_BUILD_DIR)
	$(CXX) $(ASAN_CXXFLAGS) ../tests/main_tests.cpp $(CORE_SRCS) -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

check-board-leaks: $(BENCH_BIN)
	./$(BENCH_BIN) --case board_ops --check-zero-leaks

check-leaks: $(BENCH_BIN)
	./run_bench.sh --check-zero-leaks

test-board-asan: $(ASAN_TEST_BIN)
	./$(ASAN_TEST_BIN) --board-only

test-asan: $(ASAN_TEST_BIN)
	./$(ASAN_TEST_BIN)

bench: $(BENCH_BIN)
	./run_bench.sh

clean:
	rm -rf $(BUILD_DIR) $(ASAN_BUILD_DIR)
