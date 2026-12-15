CXX ?= c++
CPPFLAGS ?= -Iinclude
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2
BUILD_DIR := build
COMMON := src/system_snapshot.cpp
CLI := $(BUILD_DIR)/northstar-system-status
TEST := $(BUILD_DIR)/system_snapshot_test
UNAME_S := $(shell uname -s)

.PHONY: all test clean

all: $(CLI)
ifeq ($(UNAME_S),Darwin)
all: $(BUILD_DIR)/northstar-system-status-service $(BUILD_DIR)/northstar-system-status-xpc
endif

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(CLI): $(COMMON) src/main.cpp include/northstar/system_snapshot.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON) src/main.cpp -o $@

$(TEST): $(COMMON) tests/system_snapshot_test.cpp include/northstar/system_snapshot.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON) tests/system_snapshot_test.cpp -o $@

ifeq ($(UNAME_S),Darwin)
$(BUILD_DIR)/northstar-system-status-service: $(COMMON) src/xpc_status_service.cpp include/northstar/system_snapshot.hpp include/northstar/xpc_status_protocol.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fblocks $(COMMON) src/xpc_status_service.cpp -lxpc -ldispatch -o $@

$(BUILD_DIR)/northstar-system-status-xpc: src/xpc_status_client.cpp include/northstar/xpc_status_protocol.hpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fblocks src/xpc_status_client.cpp -lxpc -ldispatch -o $@
endif

test: $(TEST)
	./$(TEST)

clean:
	rm -rf $(BUILD_DIR)
