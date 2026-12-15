#include "northstar/loader_policy.h"

static int marker_changed(const ns_marker *a, const ns_marker *b) {
    return a->state != b->state ||
           a->active != b->active ||
           a->candidate != b->candidate ||
           a->attempts != b->attempts ||
           a->max_attempts != b->max_attempts ||
           a->good_boots != b->good_boots;
}

ns_err ns_loader_prepare_boot(const ns_storage_ops *ops, void *context,
                              const char *path_a, const char *path_b,
                              ns_slot *out_slot, ns_marker *out_marker) {
    ns_marker marker;
    ns_marker before;
    ns_slot selected;
    ns_err err;

    if (out_slot == 0 || out_marker == 0)
        return NS_ERR_RANGE;

    err = ns_marker_store_load_best(ops, context, path_a, path_b, &marker);
    if (err != NS_OK)
        return err;

    before = marker;
    selected = ns_boot_select(&marker);

    if (marker_changed(&before, &marker)) {
        if (before.seq == UINT32_MAX)
            return NS_ERR_RANGE;
        marker.seq = before.seq + 1U;
        err = ns_marker_store_update(ops, context, path_a, path_b, &marker);
        if (err != NS_OK)
            return err;
    }

    *out_slot = selected;
    *out_marker = marker;
    return NS_OK;
}
