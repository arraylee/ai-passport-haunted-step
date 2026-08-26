#pragma once

#include "haunted/input.h"
#include "haunted/save.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool haunted_platform_init(void);
bool haunted_platform_poll_button(haunted_button_event_t *event);
bool haunted_platform_audio_write(const int16_t *samples, size_t sample_count);
bool haunted_platform_load_save(haunted_persistent_t *state, uint32_t *generation);
bool haunted_platform_store_save(const haunted_persistent_t *state, uint32_t generation);
int haunted_platform_battery_percent(void);
uint32_t haunted_platform_random_seed(void);
void haunted_platform_set_backlight(uint8_t percent);
void haunted_platform_enter_deep_sleep(void);

bool haunted_platform_lvgl_lock(int timeout_ms);
void haunted_platform_lvgl_unlock(void);
