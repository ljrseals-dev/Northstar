#include "northstar/efi_storage.h"
#include "northstar/loader_policy.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *path;
    uint8_t data[NS_MARKER_SIZE];
    size_t size;
    int exists;
} fake_file;

typedef struct {
    fake_file files[2];
    int fail_write;
    int fail_flush;
    int fail_readback;
    int flushed;
} fake_storage;

typedef struct {
    fake_file *file;
    size_t position;
} fake_handle;

static fake_file *find_file(fake_storage *storage, const char *path) {
    size_t i;
    for (i = 0; i < 2; ++i) {
        if (storage->files[i].path != 0 &&
            strcmp(storage->files[i].path, path) == 0)
            return &storage->files[i];
    }
    return 0;
}

static uintptr_t fake_open_read(void *context, const char *path, void **out) {
    fake_storage *storage = context;
    fake_file *file = find_file(storage, path);
    fake_handle *handle;
    if (file == 0 || !file->exists)
        return NS_STORAGE_NOT_FOUND;
    handle = calloc(1, sizeof(*handle));
    if (handle == 0)
        return 2;
    handle->file = file;
    *out = handle;
    return 0;
}

static uintptr_t fake_open_write(void *context, const char *path, void **out) {
    fake_storage *storage = context;
    fake_file *file = find_file(storage, path);
    fake_handle *handle;
    if (file == 0)
        return 2;
    handle = calloc(1, sizeof(*handle));
    if (handle == 0)
        return 2;
    file->exists = 1;
    file->size = 0;
    handle->file = file;
    *out = handle;
    return 0;
}

static uintptr_t fake_read(void *context, void *opaque, uint8_t *buffer,
                           size_t capacity, size_t *bytes_read) {
    fake_storage *storage = context;
    fake_handle *handle = opaque;
    size_t remaining;
    if (storage->fail_readback && storage->flushed)
        return 2;
    remaining = handle->file->size - handle->position;
    *bytes_read = remaining < capacity ? remaining : capacity;
    memcpy(buffer, handle->file->data + handle->position, *bytes_read);
    handle->position += *bytes_read;
    return 0;
}

static uintptr_t fake_write(void *context, void *opaque, const uint8_t *buffer,
                            size_t length, size_t *bytes_written) {
    fake_storage *storage = context;
    fake_handle *handle = opaque;
    if (storage->fail_write)
        return 2;
    *bytes_written = length > 5 ? 5 : length;
    memcpy(handle->file->data + handle->position, buffer, *bytes_written);
    handle->position += *bytes_written;
    if (handle->position > handle->file->size)
        handle->file->size = handle->position;
    return 0;
}

static uintptr_t fake_flush(void *context, void *opaque) {
    fake_storage *storage = context;
    (void)opaque;
    storage->flushed = 1;
    return storage->fail_flush ? 2 : 0;
}

static uintptr_t fake_close(void *context, void *opaque) {
    (void)context;
    free(opaque);
    return 0;
}

static void set_marker(fake_file *file, const ns_marker *marker) {
    ns_marker_encode(marker, file->data);
    file->size = NS_MARKER_SIZE;
    file->exists = 1;
}

int main(void) {
    fake_storage storage = {0};
    const ns_storage_ops ops = {
        fake_open_read, fake_open_write, fake_read,
        fake_write, fake_flush, fake_close
    };
    ns_marker stable = {10, NS_STABLE, NS_SLOT_A, NS_SLOT_A, 0, 3, 0};
    ns_marker next = {11, NS_PENDING, NS_SLOT_A, NS_SLOT_B, 0, 3, 0};
    ns_marker decoded;
    uint8_t encoded[NS_MARKER_SIZE];

    storage.files[0].path = "marker-a";
    storage.files[1].path = "marker-b";
    ns_marker_encode(&stable, encoded);
    memcpy(storage.files[0].data, encoded, sizeof(encoded));
    storage.files[0].size = sizeof(encoded);
    storage.files[0].exists = 1;

    assert(ns_marker_store_update(&ops, &storage, "marker-a", "marker-b",
                                  &next) == NS_OK);
    assert(ns_marker_decode(storage.files[1].data, storage.files[1].size,
                            &decoded) == NS_OK);
    assert(decoded.seq == 11);

    next.seq = 12;
    storage.fail_write = 1;
    assert(ns_marker_store_update(&ops, &storage, "marker-a", "marker-b",
                                  &next) == NS_ERR_IO);
    assert(ns_marker_decode(storage.files[1].data, storage.files[1].size,
                            &decoded) == NS_OK && decoded.seq == 11);

    storage.fail_write = 0;
    storage.fail_flush = 1;
    storage.flushed = 0;
    assert(ns_marker_store_update(&ops, &storage, "marker-a", "marker-b",
                                  &next) == NS_ERR_IO);
    assert(ns_marker_decode(storage.files[1].data, storage.files[1].size,
                            &decoded) == NS_OK && decoded.seq == 11);

    storage.fail_flush = 0;
    storage.fail_readback = 1;
    storage.flushed = 0;
    assert(ns_marker_store_update(&ops, &storage, "marker-a", "marker-b",
                                  &next) != NS_OK);
    assert(ns_marker_decode(storage.files[1].data, storage.files[1].size,
                            &decoded) == NS_OK && decoded.seq == 11);

    /* Verify attempts are persisted before candidate handoff, and rollback
     * is persisted before the confirmed slot is returned after exhaustion. */
    {
        fake_storage trial = {0};
        const ns_storage_ops trial_ops = {
            fake_open_read, fake_open_write, fake_read,
            fake_write, fake_flush, fake_close
        };
        ns_marker pending = {20, NS_PENDING, NS_SLOT_A, NS_SLOT_B, 0, 2, 0};
        ns_marker prepared;
        ns_slot selected;

        trial.files[0].path = "trial-a";
        trial.files[1].path = "trial-b";
        set_marker(&trial.files[0], &pending);

        assert(ns_marker_store_load_best(&trial_ops, &trial, "trial-a",
                                         "trial-b", &prepared) == NS_OK);
        assert(prepared.seq == 20 && prepared.state == NS_PENDING);

        assert(ns_loader_prepare_boot(&trial_ops, &trial, "trial-a",
                                      "trial-b", &selected, &prepared) == NS_OK);
        assert(selected == NS_SLOT_B);
        assert(prepared.seq == 21 && prepared.attempts == 1);
        assert(ns_marker_decode(trial.files[1].data, trial.files[1].size,
                                &decoded) == NS_OK);
        assert(decoded.seq == 21 && decoded.attempts == 1);

        assert(ns_loader_prepare_boot(&trial_ops, &trial, "trial-a",
                                      "trial-b", &selected, &prepared) == NS_OK);
        assert(selected == NS_SLOT_B);
        assert(prepared.seq == 22 && prepared.attempts == 2);

        assert(ns_loader_prepare_boot(&trial_ops, &trial, "trial-a",
                                      "trial-b", &selected, &prepared) == NS_OK);
        assert(selected == NS_SLOT_A);
        assert(prepared.seq == 23 && prepared.state == NS_ROLLING_BACK);
        assert(ns_marker_store_load_best(&trial_ops, &trial, "trial-a",
                                         "trial-b", &decoded) == NS_OK);
        assert(decoded.seq == 23 && decoded.state == NS_ROLLING_BACK);

        /* A persistence failure must suppress output values and handoff. */
        {
            fake_storage failed = {0};
            ns_marker pending_failed = {30, NS_PENDING, NS_SLOT_A, NS_SLOT_B,
                                        0, 2, 0};
            ns_slot untouched_slot = NS_SLOT_A;
            ns_marker untouched_marker = {0};
            failed.files[0].path = "fail-a";
            failed.files[1].path = "fail-b";
            set_marker(&failed.files[0], &pending_failed);
            failed.fail_write = 1;
            assert(ns_loader_prepare_boot(&trial_ops, &failed, "fail-a",
                                          "fail-b", &untouched_slot,
                                          &untouched_marker) == NS_ERR_IO);
            assert(untouched_slot == NS_SLOT_A);
            assert(untouched_marker.seq == 0);
        }
    }

    puts("test_efi_storage: all assertions passed");
    return 0;
}
