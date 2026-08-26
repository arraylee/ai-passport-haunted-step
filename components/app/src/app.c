#include "haunted/app.h"

#include "haunted/app_policy.h"
#include "haunted/game.h"
#include "haunted/platform.h"
#include "haunted/save.h"
#include "haunted/ui.h"

#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <limits.h>
#include <stdint.h>

#define IDLE_SLEEP_US (120LL * 1000000LL)

static const char *TAG = "haunted_app";
static int16_t s_tone[320];

static void play_tone(unsigned hz, unsigned duration_ms)
{
    if (hz == 0 || duration_ms == 0) return;
    const unsigned samples = duration_ms * 16u;
    const unsigned half_period = 8000u / hz + 1u;
    for (unsigned offset = 0; offset < samples; offset += 320u) {
        const unsigned count = samples - offset < 320u ? samples - offset : 320u;
        for (unsigned i = 0; i < count; ++i) {
            s_tone[i] = ((offset + i) / half_period) & 1u ? 3600 : -3600;
        }
        if (!haunted_platform_audio_write(s_tone, count)) return;
    }
}

static void render(const haunted_game_t *game)
{
    if (!haunted_platform_lvgl_lock(1000)) return;
    haunted_snapshot_t snapshot = haunted_game_snapshot(game);
    haunted_ui_render(&snapshot, haunted_platform_battery_percent());
    haunted_platform_lvgl_unlock();
}

static void feedback(const haunted_snapshot_t *before, const haunted_snapshot_t *after)
{
    if (before->phase == HAUNTED_PHASE_EVENT && after->phase == HAUNTED_PHASE_DEAD) {
        play_tone(165, 180);
    } else if (before->phase == HAUNTED_PHASE_EVENT && after->phase == HAUNTED_PHASE_READY) {
        play_tone(880, 70);
    } else if (before->phase == HAUNTED_PHASE_DEAD && after->phase == HAUNTED_PHASE_READY) {
        play_tone(660, 100);
    } else if (before->phase == HAUNTED_PHASE_SHOP && after->phase == HAUNTED_PHASE_DEAD
               && after->persistent.bones > before->persistent.bones) {
        play_tone(1040, 100);
    } else if (!after->last_command_succeeded) {
        play_tone(220, 45);
    }
}

void haunted_app_run(void)
{
    if (!haunted_platform_init()) {
        ESP_LOGE(TAG, "platform initialization failed");
        return;
    }
    haunted_persistent_t persistent;
    uint32_t generation = 0;
    if (!haunted_platform_load_save(&persistent, &generation)) {
        haunted_save_defaults(&persistent);
        generation = 0;
    }
    haunted_game_t game;
    haunted_game_init(&game, &persistent, haunted_platform_random_seed());

    if (!haunted_platform_lvgl_lock(1000)) {
        ESP_LOGE(TAG, "LVGL lock failed at startup");
        return;
    }
    haunted_ui_init();
    haunted_snapshot_t first = haunted_game_snapshot(&game);
    haunted_ui_render(&first, haunted_platform_battery_percent());
    haunted_platform_lvgl_unlock();

    const bool woke_from_sleep = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO;
    bool first_event_consumed = false;
    int64_t last_input_us = esp_timer_get_time();

    for (;;) {
        haunted_button_event_t button;
        if (haunted_platform_poll_button(&button)) {
            last_input_us = esp_timer_get_time();
            if (!haunted_app_accept_wake_event(woke_from_sleep, first_event_consumed)) {
                first_event_consumed = true;
                ESP_LOGI(TAG, "wake input consumed");
                continue;
            }
            first_event_consumed = true;
            const haunted_snapshot_t before = haunted_game_snapshot(&game);
            haunted_game_command(&game, haunted_app_map_button(button));
            const haunted_snapshot_t after = haunted_game_snapshot(&game);
            render(&game);
            feedback(&before, &after);
            if (game.persistent_changed) {
                generation = generation == UINT32_MAX ? 1u : generation + 1u;
                if (haunted_platform_store_save(&game.persistent, generation)) {
                    game.persistent_changed = false;
                } else {
                    ESP_LOGW(TAG, "save generation %lu failed; will retry",
                        (unsigned long)generation);
                }
            }
        }
        const int64_t idle_us = esp_timer_get_time() - last_input_us;
        if (haunted_app_should_auto_sleep(game.phase, idle_us)) {
            ESP_LOGI(TAG, "idle sleep from phase=%d", game.phase);
            haunted_platform_enter_deep_sleep();
            last_input_us = esp_timer_get_time();
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
