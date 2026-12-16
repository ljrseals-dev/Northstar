#include "northstar/txn.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Purpose: apply a checked state change. In: m,to. Out: NS_OK or NS_ERR_TRANSITION. */
static ns_err move(ns_marker *m, ns_state to) {
    ns_err e = ns_transition_ok((ns_state)m->state, to);
    if (e == NS_OK) m->state = to;
    return e;
}

ns_err ns_txn_begin(ns_marker *m, ns_slot c, uint8_t max) {
    if (!m || max < 1 || max > 8 || (c != NS_SLOT_A && c != NS_SLOT_B) || c == m->active) return NS_ERR_RANGE;
    ns_err e = move(m, NS_STAGING);
    if (e != NS_OK) return e;
    m->candidate = c; m->attempts = 0; m->good_boots = 0; m->max_attempts = max;
    return NS_OK;
}
ns_err ns_txn_activate(ns_marker *m) {
    if (!m) return NS_ERR_RANGE;
    if (m->state != NS_STAGING) return NS_ERR_TRANSITION;
    m->attempts = 0; m->good_boots = 0;
    return move(m, NS_PENDING);
}
ns_err ns_txn_abort_staging(ns_marker *m) {
    if (!m) return NS_ERR_RANGE;
    if (m->state != NS_STAGING) return NS_ERR_TRANSITION;
    return move(m, NS_STABLE);
}

ns_slot ns_boot_select(ns_marker *m) {
    switch (m->state) {
    case NS_PENDING: case NS_PROBATION:
        if (m->attempts >= m->max_attempts) { move(m, NS_ROLLING_BACK); return (ns_slot)m->active; }
        m->attempts++;
        return (ns_slot)m->candidate;
    case NS_COMMITTING: return (ns_slot)m->candidate;   /* already proven healthy twice */
    default: return (ns_slot)m->active;                 /* STABLE, STAGING, ROLLING_BACK */
    }
}

ns_err ns_health_report(ns_marker *m, int pass) {
    if (!m || (pass != 0 && pass != 1)) return NS_ERR_RANGE;
    if (m->state != NS_PENDING && m->state != NS_PROBATION) return NS_ERR_TRANSITION;
    if (!pass) return move(m, NS_ROLLING_BACK);
    if (m->state == NS_PENDING) { m->good_boots = 1; return move(m, NS_PROBATION); }
    if (m->good_boots < 255) m->good_boots++;
    return m->good_boots >= 2 ? move(m, NS_COMMITTING) : NS_OK;
}

ns_err ns_finalize(ns_marker *m) {
    if (!m) return NS_ERR_RANGE;
    if (m->state == NS_STABLE) return NS_OK;
    if (m->state == NS_COMMITTING) m->active = m->candidate;
    else if (m->state != NS_ROLLING_BACK) return NS_ERR_TRANSITION;
    m->state = NS_STABLE; m->candidate = m->active; m->attempts = 0; m->good_boots = 0;
    return NS_OK;
}

/* Purpose: read seq of a copy, or -1 if missing/invalid. In: path. Out: seq or -1 as long. */
static long seq_of(const char *p) {
    ns_marker t; FILE *f = fopen(p, "rb"); uint8_t b[NS_MARKER_SIZE + 1];
    if (!f) return -1;
    size_t n = fread(b, 1, sizeof b, f); fclose(f);
    return ns_marker_decode(b, n, &t) == NS_OK ? (long)t.seq : -1;
}

/* Purpose: fsync the directory containing a renamed marker. In: target path. Out: 0 or -1. */
static int sync_parent_dir(const char *path) {
    char dir[4096];
    size_t n = strlen(path);
    if (n == 0 || n >= sizeof dir) { errno = ENAMETOOLONG; return -1; }
    memcpy(dir, path, n + 1);
    char *slash = strrchr(dir, '/');
    if (!slash) {
        strcpy(dir, ".");
    } else if (slash == dir) {
        slash[1] = '\0';
    } else {
        *slash = '\0';
    }
    int fd = open(dir, O_RDONLY);
    if (fd < 0) return -1;
    int rc = fsync(fd);
    int saved = errno;
    if (close(fd) != 0 && rc == 0) { rc = -1; saved = errno; }
    errno = saved;
    return rc;
}

/* Purpose: persist to the older copy. File and directory are synced before success.
 * A directory-sync failure occurs after rename: caller must reload both copies before retrying.
 * Single-writer only; concurrent writers require external serialization. */
ns_err ns_marker_save(const char *pa, const char *pb, ns_marker *m) {
    if (!pa || !pb || !m || pa[0] == '\\0' || pb[0] == '\\0' || strcmp(pa, pb) == 0)
        return NS_ERR_RANGE;
    long sa = seq_of(pa), sb = seq_of(pb);
    const char *target = sa <= sb ? pa : pb;
    long top = sa > sb ? sa : sb;
    if (top >= (long)UINT32_MAX) return NS_ERR_RANGE;
    m->seq = (uint32_t)(top < 0 ? 1 : top + 1);

    uint8_t buf[NS_MARKER_SIZE];
    ns_marker_encode(m, buf);

    char tmp[4096];
    int n = snprintf(tmp, sizeof tmp, "%s.tmp.XXXXXX", target);
    if (n < 0 || (size_t)n >= sizeof tmp) return NS_ERR_IO;
    int fd = mkstemp(tmp);
    if (fd < 0) return NS_ERR_IO;

    size_t off = 0;
    int ok = 1;
    while (off < sizeof buf) {
        ssize_t wrote = write(fd, buf + off, sizeof buf - off);
        if (wrote < 0 && errno == EINTR) continue;
        if (wrote <= 0) { ok = 0; break; }
        off += (size_t)wrote;
    }
    if (ok && fsync(fd) != 0) ok = 0;
    if (close(fd) != 0) ok = 0;
    if (!ok) { (void)unlink(tmp); return NS_ERR_IO; }
    if (rename(tmp, target) != 0) { (void)unlink(tmp); return NS_ERR_IO; }
    if (sync_parent_dir(target) != 0) return NS_ERR_IO;
    return NS_OK;
}
