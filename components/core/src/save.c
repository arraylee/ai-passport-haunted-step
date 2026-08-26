#include "haunted/save.h"

#include <stddef.h>
#include <string.h>

#define SAVE_VERSION 1u
#define SAVE_CRC_OFFSET 28u

uint32_t haunted_crc32(const uint8_t *data, size_t length);

static void put_u16(uint8_t *dst, uint16_t value)
{
    dst[0] = (uint8_t)value;
    dst[1] = (uint8_t)(value >> 8);
}

static void put_u32(uint8_t *dst, uint32_t value)
{
    dst[0] = (uint8_t)value;
    dst[1] = (uint8_t)(value >> 8);
    dst[2] = (uint8_t)(value >> 16);
    dst[3] = (uint8_t)(value >> 24);
}

static uint16_t get_u16(const uint8_t *src)
{
    return (uint16_t)(src[0] | ((uint16_t)src[1] << 8));
}

static uint32_t get_u32(const uint8_t *src)
{
    return (uint32_t)src[0] | ((uint32_t)src[1] << 8) |
        ((uint32_t)src[2] << 16) | ((uint32_t)src[3] << 24);
}

void haunted_save_defaults(haunted_persistent_t *state)
{
    if (state) memset(state, 0, sizeof(*state));
}

bool haunted_save_encode(uint8_t out[HAUNTED_SAVE_RECORD_SIZE],
                         const haunted_persistent_t *state,
                         uint32_t generation)
{
    if (!out || !state) return false;
    memset(out, 0, HAUNTED_SAVE_RECORD_SIZE);
    memcpy(out, "LHGS", 4);
    put_u16(out + 4, SAVE_VERSION);
    put_u16(out + 6, HAUNTED_SAVE_RECORD_SIZE);
    put_u32(out + 8, generation);
    put_u32(out + 12, state->coins);
    put_u32(out + 16, state->bones);
    put_u32(out + 20, state->high_score);
    put_u32(out + SAVE_CRC_OFFSET, haunted_crc32(out, SAVE_CRC_OFFSET));
    return true;
}

bool haunted_save_decode(const uint8_t data[HAUNTED_SAVE_RECORD_SIZE],
                         haunted_persistent_t *state,
                         uint32_t *generation)
{
    if (!data || !state || !generation) return false;
    if (memcmp(data, "LHGS", 4) != 0 || get_u16(data + 4) != SAVE_VERSION ||
        get_u16(data + 6) != HAUNTED_SAVE_RECORD_SIZE) {
        return false;
    }
    if (get_u32(data + SAVE_CRC_OFFSET) != haunted_crc32(data, SAVE_CRC_OFFSET)) {
        return false;
    }
    haunted_persistent_t decoded = {
        .coins = get_u32(data + 12),
        .bones = get_u32(data + 16),
        .high_score = get_u32(data + 20),
    };
    *state = decoded;
    *generation = get_u32(data + 8);
    return true;
}
