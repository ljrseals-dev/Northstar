#include "northstar/efi_storage.h"

static int ops_valid(const ns_storage_ops *ops) {
    return ops != 0 && ops->open_read != 0 &&
           ops->open_write_truncate != 0 && ops->read != 0 &&
           ops->write != 0 && ops->flush != 0 && ops->close != 0;
}

static ns_err read_marker(const ns_storage_ops *ops, void *context,
                          const char *path, ns_marker *marker,
                          uint8_t encoded[NS_MARKER_SIZE]) {
    void *handle = 0;
    size_t total = 0;
    uint8_t extra = 0;
    size_t count = 0;
    ns_err result = NS_ERR_IO;
    uintptr_t status;

    status = ops->open_read(context, path, &handle);
    if (status == NS_STORAGE_NOT_FOUND) {
        if (handle != 0 && ops->close(context, handle) != 0)
            return NS_ERR_IO;
        return NS_ERR_NONE;
    }
    if (status != 0 || handle == 0) {
        if (handle != 0)
            (void)ops->close(context, handle);
        return NS_ERR_IO;
    }

    while (total < NS_MARKER_SIZE) {
        count = 0;
        if (ops->read(context, handle, encoded + total,
                      NS_MARKER_SIZE - total, &count) != 0)
            goto done;
        if (count == 0 || count > NS_MARKER_SIZE - total) {
            result = NS_ERR_SIZE;
            goto done;
        }
        total += count;
    }

    count = 0;
    if (ops->read(context, handle, &extra, 1, &count) != 0)
        goto done;
    if (count != 0) {
        result = NS_ERR_SIZE;
        goto done;
    }

    result = ns_marker_decode(encoded, NS_MARKER_SIZE, marker);

done:
    if (ops->close(context, handle) != 0)
        return NS_ERR_IO;
    return result;
}

static int path_equal(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] != 0 && b[i] != 0) {
        if (a[i] != b[i])
            return 0;
        ++i;
    }
    return a[i] == b[i];
}

static int marker_invalid(ns_err err) {
    return err == NS_ERR_NONE || err == NS_ERR_SIZE ||
           err == NS_ERR_MAGIC || err == NS_ERR_CRC || err == NS_ERR_RANGE;
}

static int same_bytes(const uint8_t *a, const uint8_t *b) {
    size_t i;
    for (i = 0; i < NS_MARKER_SIZE; ++i)
        if (a[i] != b[i])
            return 0;
    return 1;
}


ns_err ns_marker_store_load_best(const ns_storage_ops *ops, void *context,
                                 const char *path_a, const char *path_b,
                                 ns_marker *out_marker) {
    ns_marker a, b;
    uint8_t raw_a[NS_MARKER_SIZE], raw_b[NS_MARKER_SIZE];
    ns_err err_a, err_b;

    if (!ops_valid(ops) || path_a == 0 || path_b == 0 ||
        out_marker == 0 || path_equal(path_a, path_b))
        return NS_ERR_IO;

    err_a = read_marker(ops, context, path_a, &a, raw_a);
    err_b = read_marker(ops, context, path_b, &b, raw_b);

    if ((err_a != NS_OK && !marker_invalid(err_a)) ||
        (err_b != NS_OK && !marker_invalid(err_b)))
        return NS_ERR_IO;

    if (err_a != NS_OK && err_b != NS_OK)
        return NS_ERR_NONE;

    if (err_a == NS_OK && err_b == NS_OK) {
        if (a.seq == b.seq && !same_bytes(raw_a, raw_b))
            return NS_ERR_RANGE;
        *out_marker = a.seq >= b.seq ? a : b;
    } else if (err_a == NS_OK) {
        *out_marker = a;
    } else {
        *out_marker = b;
    }

    return NS_OK;
}

static ns_err write_verified(const ns_storage_ops *ops, void *context,
                             const char *path,
                             const uint8_t expected[NS_MARKER_SIZE]) {
    void *handle = 0;
    size_t offset = 0;
    size_t count = 0;
    int failed = 0;

    if (ops->open_write_truncate(context, path, &handle) != 0 ||
        handle == 0) {
        if (handle != 0)
            (void)ops->close(context, handle);
        return NS_ERR_IO;
    }

    while (offset < NS_MARKER_SIZE) {
        count = 0;
        if (ops->write(context, handle, expected + offset,
                       NS_MARKER_SIZE - offset, &count) != 0 ||
            count == 0 || count > NS_MARKER_SIZE - offset) {
            failed = 1;
            break;
        }
        offset += count;
    }

    if (!failed && ops->flush(context, handle) != 0)
        failed = 1;
    if (ops->close(context, handle) != 0)
        failed = 1;
    if (failed)
        return NS_ERR_IO;

    {
        uint8_t actual[NS_MARKER_SIZE];
        ns_marker decoded;
        ns_err err = read_marker(ops, context, path, &decoded, actual);
        if (err != NS_OK)
            return err;
        if (!same_bytes(expected, actual))
            return NS_ERR_IO;
    }
    return NS_OK;
}

ns_err ns_marker_store_update(const ns_storage_ops *ops, void *context,
                              const char *path_a, const char *path_b,
                              const ns_marker *next) {
    ns_marker a, b, check;
    uint8_t raw_a[NS_MARKER_SIZE], raw_b[NS_MARKER_SIZE];
    uint8_t encoded[NS_MARKER_SIZE], check_encoded[NS_MARKER_SIZE];
    ns_err err_a, err_b;
    const char *target;

    if (!ops_valid(ops) || path_a == 0 || path_b == 0 || next == 0 ||
        path_equal(path_a, path_b))
        return NS_ERR_IO;

    ns_marker_encode(next, encoded);
    if (ns_marker_decode(encoded, NS_MARKER_SIZE, &check) != NS_OK)
        return NS_ERR_RANGE;

    err_a = read_marker(ops, context, path_a, &a, raw_a);
    err_b = read_marker(ops, context, path_b, &b, raw_b);
    if ((err_a != NS_OK && !marker_invalid(err_a)) ||
        (err_b != NS_OK && !marker_invalid(err_b)))
        return NS_ERR_IO;
    if (err_a != NS_OK && err_b != NS_OK)
        return NS_ERR_NONE;

    if (err_a == NS_OK && err_b == NS_OK) {
        if (a.seq == b.seq && !same_bytes(raw_a, raw_b))
            return NS_ERR_RANGE;
        if (next->seq <= a.seq || next->seq <= b.seq)
            return NS_ERR_RANGE;
        target = a.seq <= b.seq ? path_a : path_b;
    } else if (err_a == NS_OK) {
        if (next->seq <= a.seq)
            return NS_ERR_RANGE;
        target = path_b;
    } else {
        if (next->seq <= b.seq)
            return NS_ERR_RANGE;
        target = path_a;
    }

    err_a = write_verified(ops, context, target, encoded);
    if (err_a != NS_OK)
        return err_a;

    /* Final independent decode/read-back is the success condition. */
    err_a = read_marker(ops, context, target, &check, check_encoded);
    if (err_a != NS_OK || !same_bytes(encoded, check_encoded))
        return NS_ERR_IO;
    return NS_OK;
}
