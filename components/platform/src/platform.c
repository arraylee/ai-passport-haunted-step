#include "haunted/platform.h"

#include "platform_internal.h"
#include "haunted/board_contract.h"

#include "esp_log.h"
#include "esp_random.h"

static const char *TAG = "haunted_platform";
static haunted_board_contract_t s_board;

bool haunted_platform_init(void)
{
    s_board = haunted_board_contract_default();
    const bool storage_ok = haunted_save_nvs_init();
    const bool display_ok = haunted_display_init(&s_board);
    const bool lvgl_ok = display_ok && haunted_lvgl_init(&s_board);
    const bool button_ok = haunted_button_init(&s_board);
    const bool audio_ok = haunted_audio_init(&s_board);
    const bool battery_ok = haunted_battery_init(&s_board);
    ESP_LOGI(TAG,
        "init display=%d lvgl=%d buttons=%d audio=%d battery=%d nvs=%d",
        display_ok, lvgl_ok, button_ok, audio_ok, battery_ok, storage_ok);
    if (display_ok) {
        haunted_display_set_backlight(72);
    }
    return display_ok && lvgl_ok && button_ok && storage_ok;
}

bool haunted_platform_poll_button(haunted_button_event_t *event)
{
    return haunted_button_poll(event);
}

bool haunted_platform_audio_write(const int16_t *samples, size_t sample_count)
{
    return haunted_audio_write_pcm(samples, sample_count);
}

bool haunted_platform_load_save(haunted_persistent_t *state, uint32_t *generation)
{
    return haunted_save_nvs_load(state, generation);
}

bool haunted_platform_store_save(const haunted_persistent_t *state, uint32_t generation)
{
    return haunted_save_nvs_store(state, generation);
}

int haunted_platform_battery_percent(void)
{
    return haunted_battery_percent();
}

uint32_t haunted_platform_random_seed(void)
{
    return esp_random();
}

void haunted_platform_set_backlight(uint8_t percent)
{
    haunted_display_set_backlight(percent);
}

bool haunted_platform_lvgl_lock(int timeout_ms)
{
    return haunted_lvgl_lock(timeout_ms);
}

void haunted_platform_lvgl_unlock(void)
{
    haunted_lvgl_unlock();
}
