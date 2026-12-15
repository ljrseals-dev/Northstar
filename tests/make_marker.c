#include "northstar/boot_state.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    ns_state state;
    if (strcmp(argv[2], "stable") == 0) state = NS_STABLE;
    else if (strcmp(argv[2], "pending") == 0) state = NS_PENDING;
    else if (strcmp(argv[2], "rolling-back") == 0) state = NS_ROLLING_BACK;
    else return 2;

    ns_marker marker = {state == NS_STABLE ? 1u : 2u, (uint8_t)state, NS_SLOT_A,
                        state == NS_STABLE ? NS_SLOT_A : NS_SLOT_B,
                        0, 3, 0};
    uint8_t bytes[NS_MARKER_SIZE];
    ns_marker_encode(&marker, bytes);
    FILE *f = fopen(argv[1], "wb");
    if (!f) return 1;
    int ok = fwrite(bytes, 1, sizeof bytes, f) == sizeof bytes;
    if (fflush(f) != 0 || fsync(fileno(f)) != 0) ok = 0;
    if (fclose(f) != 0) ok = 0;
    return ok ? 0 : 1;
}
