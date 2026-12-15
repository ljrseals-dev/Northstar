CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O2 -Iinclude
all: build/northstar build/test_boot_state
build/northstar: cli/northstar.c src/boot_state.c | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_boot_state: tests/test_boot_state.c src/boot_state.c | build
	$(CC) $(CFLAGS) $^ -o $@
build: ; mkdir -p build
test: all ; build/test_boot_state
clean: ; rm -rf build
