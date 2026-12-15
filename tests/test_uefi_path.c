#include "northstar/uefi_path.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_invalid(const char *path) {
    uint16_t out[NS_UEFI_PATH_CAPACITY];
    assert(ns_uefi_path_to_utf16(path, out) == NS_UEFI_PATH_INVALID);
}

int main(void) {
    uint16_t out[NS_UEFI_PATH_CAPACITY];
    char max_path[NS_UEFI_PATH_CAPACITY + 1U];
    char overlong_path[NS_UEFI_PATH_CAPACITY + 1U];
    size_t i;

    assert(ns_uefi_path_to_utf16("\\EFI\\NORTHSTAR\\marker-a", out) ==
           NS_UEFI_PATH_OK);
    assert(out[0] == (uint16_t)'\\');
    assert(out[1] == (uint16_t)'E');
    assert(out[23] == 0U);

    expect_invalid(0);
    expect_invalid("EFI\\marker");
    expect_invalid("\\");
    expect_invalid("\\EFI\\");
    expect_invalid("\\EFI\\\\marker");
    expect_invalid("\\EFI\\.\\marker");
    expect_invalid("\\EFI\\..\\marker");
    expect_invalid("\\EFI/marker");
    expect_invalid("\\EFI\\bad\nname");
    { const char del_path[] = { '\\', 'E', 'F', 'I', '\\', 0x7f, '\0' };
      expect_invalid(del_path); }

    max_path[0] = '\\';
    for (i = 1U; i < NS_UEFI_PATH_CAPACITY - 1U; ++i)
        max_path[i] = 'a';
    max_path[NS_UEFI_PATH_CAPACITY - 1U] = '\0';
    assert(ns_uefi_path_to_utf16(max_path, out) == NS_UEFI_PATH_OK);
    assert(out[NS_UEFI_PATH_CAPACITY - 1U] == 0U);

    overlong_path[0] = '\\';
    for (i = 1U; i < NS_UEFI_PATH_CAPACITY; ++i)
        overlong_path[i] = 'a';
    overlong_path[NS_UEFI_PATH_CAPACITY] = '\0';
    assert(ns_uefi_path_to_utf16(overlong_path, out) ==
           NS_UEFI_PATH_TOO_LONG);

    puts("test_uefi_path: all assertions passed");
    return 0;
}
