#ifndef NORTHSTAR_UEFI_PATH_H
#define NORTHSTAR_UEFI_PATH_H

#include <stdint.h>

#define NS_UEFI_PATH_CAPACITY 256U

typedef enum {
    NS_UEFI_PATH_OK = 0,
    NS_UEFI_PATH_INVALID,
    NS_UEFI_PATH_TOO_LONG
} ns_uefi_path_result;

/*
 * Convert a bounded absolute UEFI path to UTF-16.
 *
 * Accepted paths:
 * - begin with one backslash;
 * - contain non-empty filename components;
 * - contain no "." or ".." components;
 * - contain only ASCII characters other than controls and '/'.
 *
 * The output is usable only when NS_UEFI_PATH_OK is returned.
 * At most 255 path characters plus the terminator are accepted.
 */
ns_uefi_path_result ns_uefi_path_to_utf16(
    const char *path, uint16_t out[NS_UEFI_PATH_CAPACITY]);

#endif
