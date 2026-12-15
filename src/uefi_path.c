#include "northstar/uefi_path.h"

static int component_is_dot(const char *path, unsigned start,
                            unsigned end) {
    unsigned length = end - start;
    return (length == 1U && path[start] == '.') ||
           (length == 2U && path[start] == '.' && path[start + 1U] == '.');
}

ns_uefi_path_result ns_uefi_path_to_utf16(
    const char *path, uint16_t out[NS_UEFI_PATH_CAPACITY]) {
    unsigned i;
    unsigned component_start = 1U;

    if (path == 0 || out == 0 || path[0] != '\\')
        return NS_UEFI_PATH_INVALID;

    out[0] = (uint16_t)'\\';

    for (i = 1U; i < NS_UEFI_PATH_CAPACITY; ++i) {
        unsigned char ch = (unsigned char)path[i];

        if (ch == 0U) {
            if (i == component_start ||
                component_is_dot(path, component_start, i))
                return NS_UEFI_PATH_INVALID;
            out[i] = 0U;
            return NS_UEFI_PATH_OK;
        }

        if (ch == (unsigned char)'\\') {
            if (i == component_start ||
                component_is_dot(path, component_start, i))
                return NS_UEFI_PATH_INVALID;
            out[i] = (uint16_t)ch;
            component_start = i + 1U;
            continue;
        }

        if (ch < 0x20U || ch >= 0x7fU || ch == (unsigned char)'/')
            return NS_UEFI_PATH_INVALID;

        out[i] = (uint16_t)ch;
        if (i + 1U == NS_UEFI_PATH_CAPACITY)
            return NS_UEFI_PATH_TOO_LONG;
    }

    return NS_UEFI_PATH_TOO_LONG;
}
