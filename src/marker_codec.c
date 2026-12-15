#include "northstar/boot_state.h"

/*
 * Portable NST1 codec.
 *
 * Deliberately limited to fixed-width integer operations and local buffers:
 * no file I/O, allocation, POSIX calls, EFI calls, or libc string routines.
 * This is a serialization boundary, not a persistence implementation.
 */

#define NS_MARKER_MAGIC 0x4E535431u /* "NST1" */

static void put32(uint8_t *p, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        p[i] = (uint8_t)(value >> (8u * i));
}

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static uint32_t marker_crc32(const uint8_t *data, size_t length) {
    uint32_t crc = 0xFFFFFFFFu;

    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit) {
            const uint32_t mask = 0u - (crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

void ns_marker_encode(const ns_marker *marker,
                      uint8_t buffer[NS_MARKER_SIZE]) {
    for (size_t i = 0; i < NS_MARKER_SIZE; ++i)
        buffer[i] = 0;

    put32(buffer, NS_MARKER_MAGIC);
    put32(buffer + 4, marker->seq);
    buffer[8] = marker->state;
    buffer[9] = marker->active;
    buffer[10] = marker->candidate;
    buffer[11] = marker->attempts;
    buffer[12] = marker->max_attempts;
    buffer[13] = marker->good_boots;
    put32(buffer + 16, marker_crc32(buffer, 16));
}

ns_err ns_marker_decode(const uint8_t *buffer, size_t length,
                        ns_marker *marker) {
    if (buffer == NULL || marker == NULL || length != NS_MARKER_SIZE)
        return NS_ERR_SIZE;
    if (get32(buffer) != NS_MARKER_MAGIC)
        return NS_ERR_MAGIC;
    if (get32(buffer + 16) != marker_crc32(buffer, 16))
        return NS_ERR_CRC;
    if (buffer[8] > NS_ROLLING_BACK ||
        buffer[9] > NS_SLOT_B ||
        buffer[10] > NS_SLOT_B ||
        buffer[12] == 0)
        return NS_ERR_RANGE;

    marker->seq = get32(buffer + 4);
    marker->state = buffer[8];
    marker->active = buffer[9];
    marker->candidate = buffer[10];
    marker->attempts = buffer[11];
    marker->max_attempts = buffer[12];
    marker->good_boots = buffer[13];
    return NS_OK;
}
