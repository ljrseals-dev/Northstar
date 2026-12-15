/* Transaction logic over ns_marker. Pure state changes + atomic-ish persistence. */
#ifndef NORTHSTAR_TXN_H
#define NORTHSTAR_TXN_H
#include "northstar/boot_state.h"

/* Purpose: start staging. In: non-null m (must be STABLE), valid candidate slot (!= active), max boot attempts (1..8).
 * Out: m -> STAGING; NS_OK, NS_ERR_TRANSITION, or NS_ERR_RANGE for invalid arguments. */
ns_err ns_txn_begin(ns_marker *m, ns_slot candidate, uint8_t max_attempts);
/* Purpose: staged+verified candidate is activated. In: non-null m (STAGING). Out: m -> PENDING, attempts=0. */
ns_err ns_txn_activate(ns_marker *m);
/* Purpose: abandon staging before activation. In: non-null m (STAGING). Out: m -> STABLE. */
ns_err ns_txn_abort_staging(ns_marker *m);
/* Purpose: loader-side slot choice at every boot; owns bounded attempts.
 * In: m. Out: slot to boot; m may change (attempts++ or -> ROLLING_BACK when exhausted). */
ns_slot ns_boot_select(ns_marker *m);
/* Purpose: userspace health result for the CURRENT candidate boot (PENDING/PROBATION only); m non-null and pass exactly 0 or 1.
 * pass: PENDING->PROBATION (good=1), PROBATION->COMMITTING when good>=2. fail: -> ROLLING_BACK.
 * Out: NS_OK or NS_ERR_TRANSITION if not in a trial state. */
ns_err ns_health_report(ns_marker *m, int pass);
/* Purpose: close COMMITTING (active=candidate) or ROLLING_BACK (active unchanged); m non-null. Always -> STABLE,
 * clearing candidate/attempts/good_boots. Idempotent on STABLE. Out: NS_OK. */
ns_err ns_finalize(ns_marker *m);
/* Purpose: persist marker to the OLDER copy via tmp+fsync+rename; newer copy stays intact.
 * In: paths, m (seq is bumped here). Out: NS_OK or NS_ERR_IO. */
ns_err ns_marker_save(const char *pa, const char *pb, ns_marker *m);
#endif
