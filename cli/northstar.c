/* northstar status [--json] <A> <B>      read-only; exit 0 stable, 10 txn active, 20 no marker
 * northstar rollback --check <A> <B>     read-only; exit 0 nothing to roll back, 10 rollback would apply,
 *                                        20 no marker. Never modifies anything.   usage error: 2 */
#include "northstar/boot_state.h"
#include <stdio.h>
#include <string.h>

/* Purpose: print status. In: m,json. Out: exit code. */
static int do_status(const ns_marker *m, int json) {
    if (json)
        printf("{\"ok\":true,\"state\":\"%s\",\"active\":\"%c\",\"candidate\":\"%c\",\"attempts\":%u,\"max\":%u,\"good_boots\":%u,\"seq\":%u}\n",
               ns_state_name(m->state), 'A'+m->active, 'A'+m->candidate, m->attempts, m->max_attempts, m->good_boots, m->seq);
    else
        printf("state=%s active=%c candidate=%c attempts=%u/%u good_boots=%u seq=%u\n",
               ns_state_name(m->state), 'A'+m->active, 'A'+m->candidate, m->attempts, m->max_attempts, m->good_boots, m->seq);
    return m->state == NS_STABLE ? 0 : 10;
}
/* Purpose: report whether a rollback is pending/possible. In: m. Out: exit code. */
static int do_rollback_check(const ns_marker *m) {
    int needed = m->state == NS_PENDING || m->state == NS_PROBATION || m->state == NS_ROLLING_BACK;
    printf(needed ? "rollback would apply: boot %c, discard candidate %c\n" : "nothing to roll back (active %c)\n",
           'A'+m->active, 'A'+m->candidate);
    return needed ? 10 : 0;
}
/* Purpose: CLI entry. In: argv. Out: exit code. */
int main(int argc, char **argv) {
    int json = 0, i = 2;
    if (argc >= 3 && !strcmp(argv[1], "status")) { if (!strcmp(argv[2], "--json")) { json = 1; i = 3; } }
    else if (argc >= 3 && !strcmp(argv[1], "rollback") && !strcmp(argv[2], "--check")) i = 3;
    else goto usage;
    if (argc != i + 2) goto usage;
    ns_marker m;
    ns_err e = ns_marker_load_best(argv[i], argv[i + 1], &m);
    if (e != NS_OK) {
        printf(json ? "{\"ok\":false,\"error\":\"%s\"}\n" : "no valid boot marker (%s)\n", ns_err_name(e));
        return 20;
    }
    return !strcmp(argv[1], "status") ? do_status(&m, json) : do_rollback_check(&m);
usage:
    fprintf(stderr, "usage: northstar status [--json] <A> <B> | northstar rollback --check <A> <B>\n");
    return 2;
}
