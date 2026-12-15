#ifndef NORTHSTAR_EFI_STORAGE_H
#define NORTHSTAR_EFI_STORAGE_H

#include "northstar/boot_state.h"

/*
 * EFI-facing storage transaction seam.
 *
 * This module deliberately knows no EFI headers or POSIX APIs. A future
 * GNU-EFI binding must map these callbacks to EFI_FILE_PROTOCOL operations
 * and preserve their status/byte-count semantics. Host fakes can exercise
 * ordering and failure handling, but cannot establish firmware durability.
 */
/* EFI binding maps EFI_NOT_FOUND to this distinct open_read result. */
#define NS_STORAGE_NOT_FOUND ((uintptr_t)1)

typedef struct {
    uintptr_t (*open_read)(void *context, const char *path, void **handle);
    uintptr_t (*open_write_truncate)(void *context, const char *path, void **handle);
    uintptr_t (*read)(void *context, void *handle, uint8_t *buffer,
                size_t capacity, size_t *bytes_read);
    uintptr_t (*write)(void *context, void *handle, const uint8_t *buffer,
                 size_t length, size_t *bytes_written);
    uintptr_t (*flush)(void *context, void *handle);
    uintptr_t (*close)(void *context, void *handle);
} ns_storage_ops;

/*
 * Read two copies, select the highest valid sequence, then replace only the
 * other (older/invalid) copy. The new marker must have a strictly greater
 * sequence. Every write is flushed, closed, reopened and byte-verified.
 *
 * Returns NS_OK only after read-back validation. Any uncertain write result
 * returns an error; caller must not hand off to a candidate on that result.
 */
ns_err ns_marker_store_update(const ns_storage_ops *ops, void *context,
                              const char *path_a, const char *path_b,
                              const ns_marker *next);

#endif
