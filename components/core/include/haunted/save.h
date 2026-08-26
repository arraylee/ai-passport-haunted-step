#pragma once

#include "haunted/game.h"

#include <stdbool.h>
#include <stdint.h>

#define HAUNTED_SAVE_RECORD_SIZE 32u

void haunted_save_defaults(haunted_persistent_t *state);
bool haunted_save_encode(uint8_t out[HAUNTED_SAVE_RECORD_SIZE],
                         const haunted_persistent_t *state,
                         uint32_t generation);
bool haunted_save_decode(const uint8_t data[HAUNTED_SAVE_RECORD_SIZE],
                         haunted_persistent_t *state,
                         uint32_t *generation);
