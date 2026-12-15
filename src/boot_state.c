#include "northstar/boot_state.h"
#include <stdio.h>
#include <string.h>

#define MAGIC 0x4E535431u /* "NST1" */

/* Purpose: CRC32 (IEEE). In: data,len. Out: checksum. */
static uint32_t crc32(const uint8_t *d, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (-(c & 1)));
    }
    return ~c;
}
static void put32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8*i)); }
static uint32_t get32(const uint8_t *p) { return p[0] | p[1]<<8 | p[2]<<16 | (uint32_t)p[3]<<24; }

void ns_marker_encode(const ns_marker *m, uint8_t b[NS_MARKER_SIZE]) {
    memset(b, 0, NS_MARKER_SIZE);
    put32(b, MAGIC); put32(b + 4, m->seq);
    b[8] = m->state; b[9] = m->active; b[10] = m->candidate;
    b[11] = m->attempts; b[12] = m->max_attempts; b[13] = m->good_boots;
    put32(b + 16, crc32(b, 16));
}

ns_err ns_marker_decode(const uint8_t *b, size_t len, ns_marker *m) {
    if (len != NS_MARKER_SIZE) return NS_ERR_SIZE;
    if (get32(b) != MAGIC) return NS_ERR_MAGIC;
    if (get32(b + 16) != crc32(b, 16)) return NS_ERR_CRC;
    if (b[8] > NS_ROLLING_BACK || b[9] > 1 || b[10] > 1 || b[12] == 0) return NS_ERR_RANGE;
    m->seq = get32(b + 4); m->state = b[8]; m->active = b[9]; m->candidate = b[10];
    m->attempts = b[11]; m->max_attempts = b[12]; m->good_boots = b[13];
    return NS_OK;
}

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
