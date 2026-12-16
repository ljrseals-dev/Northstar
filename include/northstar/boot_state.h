/* NORTHSTAR marker types and codec API. The NST1 codec has no OS dependencies.
 * File-backed helpers declared below are host/POSIX code, not EFI interfaces. */
#ifndef NORTHSTAR_BOOT_STATE_H
#define NORTHSTAR_BOOT_STATE_H
#include <stdint.h>
#include <stddef.h>

typedef enum { NS_SLOT_A = 0, NS_SLOT_B = 1 } ns_slot;
typedef enum { NS_STABLE = 0, NS_STAGING, NS_PENDING, NS_PROBATION,
               NS_COMMITTING, NS_ROLLING_BACK } ns_state;

typedef struct {
    uint32_t seq;          /* monotonically increasing write counter */
    uint8_t  state;        /* ns_state */
    uint8_t  active;       /* ns_slot confirmed/booted slot */
    uint8_t  candidate;    /* ns_slot being trialled (valid if not STABLE) */
    uint8_t  attempts;     /* boot attempts used for candidate */
    uint8_t  max_attempts; /* bound on attempts before rollback */
    uint8_t  good_boots;   /* healthy boots seen (probation needs 2) */
} ns_marker;

#define NS_MARKER_SIZE 20
typedef enum { NS_OK = 0, NS_ERR_SIZE, NS_ERR_MAGIC, NS_ERR_CRC,
               NS_ERR_RANGE, NS_ERR_TRANSITION, NS_ERR_IO, NS_ERR_NONE } ns_err;

/* Purpose: serialize marker. In: m. Out: buf[NS_MARKER_SIZE] with CRC32. */
void ns_marker_encode(const ns_marker *m, uint8_t buf[NS_MARKER_SIZE]);
/* Purpose: validate + parse. In: buf,len. Out: m; NS_OK or error code. */
ns_err ns_marker_decode(const uint8_t *buf, size_t len, ns_marker *m);
/* Purpose: check a state transition is legal. In: from,to. Out: NS_OK/NS_ERR_TRANSITION. */
ns_err ns_transition_ok(ns_state from, ns_state to);
/* Host/POSIX helper only: pick the valid file copy with highest seq. Requires distinct, non-empty paths and non-null output; invalid arguments return NS_ERR_RANGE.
 * Not an EFI/ESP API. In: paths of two marker copies. Out: m; NS_ERR_NONE if neither valid. */
ns_err ns_marker_load_best(const char *pa, const char *pb, ns_marker *m);
const char *ns_state_name(ns_state s);
const char *ns_err_name(ns_err e);
#endif
