/* northstar status [--json] <markerA> <markerB>
 * Exit: 0 stable, 10 transaction in progress, 20 no valid marker, 2 usage. Read-only. */
#include "northstar/boot_state.h"
#include <stdio.h>
#include <string.h>

/* Purpose: CLI entry. In: argv. Out: exit code above. */
int main(int argc, char **argv) {
    int json = argc > 1 && !strcmp(argv[argc > 1 ? 2 : 1], "--json") && argc == 5;
    int base = json ? 3 : 2;
    if (argc < 2 || strcmp(argv[1], "status") || argc != base + 2) {
        fprintf(stderr, "usage: northstar status [--json] <markerA> <markerB>\n");
        return 2;
    }
    ns_marker m;
    ns_err e = ns_marker_load_best(argv[base], argv[base + 1], &m);
    if (e != NS_OK) {
        printf(json ? "{\"ok\":false,\"error\":\"%s\"}\n" : "no valid boot marker (%s)\n", ns_err_name(e));
        return 20;
    }
    if (json)
        printf("{\"ok\":true,\"state\":\"%s\",\"active\":\"%c\",\"candidate\":\"%c\",\"attempts\":%u,\"max\":%u,\"good_boots\":%u,\"seq\":%u}\n",
               ns_state_name(m.state), 'A'+m.active, 'A'+m.candidate, m.attempts, m.max_attempts, m.good_boots, m.seq);
    else
        printf("state=%s active=%c candidate=%c attempts=%u/%u good_boots=%u seq=%u\n",
               ns_state_name(m.state), 'A'+m.active, 'A'+m.candidate, m.attempts, m.max_attempts, m.good_boots, m.seq);
    return m.state == NS_STABLE ? 0 : 10;
}
