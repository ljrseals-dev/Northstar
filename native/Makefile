CXX ?= c++
CPPFLAGS ?= -Iinclude
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2
BUILD_DIR := build
COMMON := src/system_snapshot.cpp
CLI := $(BUILD_DIR)/northstar-system-status
TEST := $(BUILD_DIR)/system_snapshot_test

.PHONY: all test clean

all: $(CLI)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(CLI): $(COMMON) src/main.cpp include/northstar/system_snapshot.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON) src/main.cpp -o $@

$(TEST): $(COMMON) tests/system_snapshot_test.cpp include/northstar/system_snapshot.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON) tests/system_snapshot_test.cpp -o $@

test: $(TEST)
	./$(TEST)

clean:
	rm -rf $(BUILD_DIR)
