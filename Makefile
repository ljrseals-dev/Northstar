CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -O2 -Iinclude
LIB = src/boot_state.c src/txn.c
all: build/northstar build/test_boot_state build/test_txn build/make_marker
build/northstar: cli/northstar.c $(LIB) | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_boot_state: tests/test_boot_state.c $(LIB) | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_txn: tests/test_txn.c $(LIB) | build
	$(CC) $(CFLAGS) $^ -o $@
build/make_marker: tests/make_marker.c src/boot_state.c | build
	$(CC) $(CFLAGS) $^ -o $@
build: ; mkdir -p build
test: all
	build/test_boot_state
	build/test_txn
	sh tests/test_cli.sh build/northstar build/make_marker
clean: ; rm -rf build
