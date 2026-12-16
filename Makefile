CC ?= cc
CXX ?= c++
CFLAGS ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -O2 -Iinclude
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude
LIB = src/marker_codec.c src/boot_state.c src/txn.c src/efi_storage.c src/loader_policy.c

all: build/northstar build/test_boot_state build/test_txn build/test_efi_storage build/test_uefi_path build/make_marker build/marker_codec_freestanding.o build/robotics-test

build/northstar: cli/northstar.c $(LIB) | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_boot_state: tests/test_boot_state.c $(LIB) | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_txn: tests/test_txn.c $(LIB) | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_efi_storage: tests/test_efi_storage.c src/marker_codec.c src/boot_state.c src/efi_storage.c src/txn.c src/loader_policy.c | build
	$(CC) $(CFLAGS) $^ -o $@
build/test_uefi_path: tests/test_uefi_path.c src/uefi_path.c include/northstar/uefi_path.h | build
	$(CC) $(CFLAGS) tests/test_uefi_path.c src/uefi_path.c -o $@
build/make_marker: tests/make_marker.c src/marker_codec.c src/boot_state.c | build
	$(CC) $(CFLAGS) $^ -o $@
build/marker_codec_freestanding.o: src/marker_codec.c include/northstar/boot_state.h | build
	$(CC) -std=c11 -ffreestanding -fno-builtin -Wall -Wextra -Werror -Iinclude -c $< -o $@
build/robotics-test: tests/robotics/test_robotics.cpp include/northstar/robotics/core.hpp include/northstar/robotics/platforms.hpp include/northstar/robotics/mock_robot.hpp include/northstar/robotics/validation.hpp include/northstar/robotics/transport.hpp include/northstar/robotics/protocol.hpp include/northstar/robotics/device_session.hpp | build
	$(CXX) $(CXXFLAGS) tests/robotics/test_robotics.cpp -o $@
build: ; mkdir -p build
test: all
	build/test_boot_state
	build/test_txn
	build/test_efi_storage
	build/test_uefi_path
	sh tests/test_cli.sh build/northstar build/make_marker
	build/robotics-test
clean: ; rm -rf build
