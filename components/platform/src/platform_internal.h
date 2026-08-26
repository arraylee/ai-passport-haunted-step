#pragma once

#include "haunted/board_contract.h"
#include "haunted/input.h"
#include "haunted/save.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool haunted_display_init(const haunted_board_contract_t *board);
void *haunted_display_panel_handle(void);
void *haunted_display_io_handle(void);
void haunted_display_set_backlight(uint8_t percent);
bool haunted_lvgl_init(const haunted_board_contract_t *board);
bool haunted_lvgl_lock(int timeout_ms);
void haunted_lvgl_unlock(void);

bool haunted_button_init(const haunted_board_contract_t *board);
bool haunted_button_poll(haunted_button_event_t *event);

bool haunted_audio_init(const haunted_board_contract_t *board);
bool haunted_audio_write_pcm(const int16_t *samples, size_t sample_count);

bool haunted_battery_init(const haunted_board_contract_t *board);
int haunted_battery_percent(void);

bool haunted_save_nvs_init(void);
bool haunted_save_nvs_load(haunted_persistent_t *state, uint32_t *generation);
bool haunted_save_nvs_store(const haunted_persistent_t *state, uint32_t generation);
