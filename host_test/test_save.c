#include "haunted/save.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_defaults_are_safe(void)
{
    haunted_persistent_t state = {9, 9, 9};
    haunted_save_defaults(&state);
    assert(state.coins == 0);
    assert(state.bones == 0);
    assert(state.high_score == 0);
}

static void test_round_trip_preserves_state_and_generation(void)
{
    haunted_persistent_t input = {123, 17, 88};
    haunted_persistent_t output = {0};
    uint8_t record[HAUNTED_SAVE_RECORD_SIZE];
    uint32_t generation = 0;
    assert(haunted_save_encode(record, &input, 42));
    assert(haunted_save_decode(record, &output, &generation));
    assert(output.coins == input.coins);
    assert(output.bones == input.bones);
    assert(output.high_score == input.high_score);
    assert(generation == 42);
}

static void test_corrupt_crc_is_rejected_without_touching_output(void)
{
    haunted_persistent_t input = {4, 5, 6};
    haunted_persistent_t output = {91, 92, 93};
    uint8_t record[HAUNTED_SAVE_RECORD_SIZE];
    uint32_t generation = 77;
    assert(haunted_save_encode(record, &input, 1));
    record[15] ^= 0x80;
    assert(!haunted_save_decode(record, &output, &generation));
    assert(output.coins == 91 && output.bones == 92 && output.high_score == 93);
    assert(generation == 77);
}

static void test_wrong_magic_and_version_are_rejected(void)
{
    haunted_persistent_t input = {1, 2, 3};
    haunted_persistent_t output = {0};
    uint8_t record[HAUNTED_SAVE_RECORD_SIZE];
    uint32_t generation = 0;
    assert(haunted_save_encode(record, &input, 1));
    record[0] = 'X';
    assert(!haunted_save_decode(record, &output, &generation));
    assert(haunted_save_encode(record, &input, 1));
    record[4] = 2;
    assert(!haunted_save_decode(record, &output, &generation));
}

int main(void)
{
    test_defaults_are_safe();
    test_round_trip_preserves_state_and_generation();
    test_corrupt_crc_is_rejected_without_touching_output();
    test_wrong_magic_and_version_are_rejected();
    puts("save tests passed");
    return 0;
}
