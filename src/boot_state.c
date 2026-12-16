#include "northstar/boot_state.h"
#include <stdio.h>
#include <string.h>

ns_err ns_transition_ok(ns_state f, ns_state t) {
    switch (f) {
    case NS_STABLE:      return t == NS_STAGING ? NS_OK : NS_ERR_TRANSITION;
    case NS_STAGING:     return (t == NS_PENDING || t == NS_STABLE) ? NS_OK : NS_ERR_TRANSITION;
    case NS_PENDING:     return (t == NS_PROBATION || t == NS_ROLLING_BACK) ? NS_OK : NS_ERR_TRANSITION;
    case NS_PROBATION:   return (t == NS_COMMITTING || t == NS_ROLLING_BACK) ? NS_OK : NS_ERR_TRANSITION;
    case NS_COMMITTING:  return t == NS_STABLE ? NS_OK : NS_ERR_TRANSITION;
    case NS_ROLLING_BACK:return t == NS_STABLE ? NS_OK : NS_ERR_TRANSITION;
    }
    return NS_ERR_TRANSITION;
}

/* Purpose: read and decode one file. In: path. Out: m; error code. */
static ns_err load_one(const char *p, ns_marker *m) {
    uint8_t buf[NS_MARKER_SIZE + 1];
    FILE *f = fopen(p, "rb");
    if (!f) return NS_ERR_IO;
    size_t n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    return ns_marker_decode(buf, n, m);
}

ns_err ns_marker_load_best(const char *pa, const char *pb, ns_marker *m) {
    if (!pa || !pb || !m || pa[0] == '\\0' || pb[0] == '\\0' || strcmp(pa, pb) == 0)
        return NS_ERR_RANGE;
    ns_marker a, b;
    int va = load_one(pa, &a) == NS_OK, vb = load_one(pb, &b) == NS_OK;
    if (!va && !vb) return NS_ERR_NONE;
    *m = (va && (!vb || a.seq >= b.seq)) ? a : b;
    return NS_OK;
}

const char *ns_state_name(ns_state s) {
    static const char *n[] = {"STABLE","STAGING","PENDING","PROBATION","COMMITTING","ROLLING_BACK"};
    return s <= NS_ROLLING_BACK ? n[s] : "UNKNOWN";
}
const char *ns_err_name(ns_err e) {
    static const char *n[] = {"ok","bad-size","bad-magic","bad-crc","out-of-range","illegal-transition","io-error","no-valid-marker"};
    return e <= NS_ERR_NONE ? n[e] : "unknown";
}
