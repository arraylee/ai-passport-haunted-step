#include "platform_internal.h"

#include "haunted/board_config.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "esp_timer.h"

static const uint16_t BUTTON_MV[HAUNTED_BUTTON_COUNT][2] = {
    {0, 150},
    {150, 447},
    {447, 1900},
};

static adc_oneshot_unit_handle_t s_adc;
static adc_channel_t s_channel;
static const char *TAG = "haunted_button";
static int s_last_raw;
static int s_last_mv;
static int s_candidate = -1;
static int s_stable = -1;
static int64_t s_candidate_since;
static int64_t s_ok_pressed_at;
static bool s_back_emitted;

static int sample_button(void)
{
    int raw = 0;
    if (s_adc == NULL || adc_oneshot_read(s_adc, s_channel, &raw) != ESP_OK) {
        return -1;
    }
    const int mv = raw * 3300 / 4095;
    s_last_raw = raw;
    s_last_mv = mv;
    for (int index = 0; index < HAUNTED_BUTTON_COUNT; ++index) {
        if (mv >= BUTTON_MV[index][0] && mv < BUTTON_MV[index][1]) {
            return index;
        }
    }
    return -1;
}

bool haunted_button_init(const haunted_board_contract_t *board)
{
    if (board == NULL) {
        return false;
    }
    const adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = ADC_UNIT_1,
    };
    if (adc_oneshot_new_unit(&unit_config, &s_adc) != ESP_OK) {
        return false;
    }
    s_channel = (adc_channel_t)board->btn_adc_channel;
    const adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    return adc_oneshot_config_channel(s_adc, s_channel, &channel_config) == ESP_OK;
}

bool haunted_button_poll(haunted_button_event_t *event)
{
    if (event == NULL) {
        return false;
    }
    const int64_t now = esp_timer_get_time();
    const int sample = sample_button();
    if (sample != s_candidate) {
        s_candidate = sample;
        s_candidate_since = now;
        ESP_LOGI(TAG, "candidate=%d raw=%d approx_mv=%d",
            sample, s_last_raw, s_last_mv);
        return false;
    }
    if (sample != s_stable
        && now - s_candidate_since >= HAUNTED_BUTTON_DEBOUNCE_MS * 1000LL) {
        const int previous = s_stable;
        s_stable = sample;
        if (s_stable == 0 || s_stable == 1) {
            *event = s_stable == 0 ? HAUNTED_BTN_TOP : HAUNTED_BTN_MIDDLE;
            ESP_LOGI(TAG, "event=%d stable=%d", *event, s_stable);
            return true;
        }
        if (s_stable == 2) {
            s_ok_pressed_at = now;
            s_back_emitted = false;
        } else if (previous == 2 && !s_back_emitted) {
            *event = HAUNTED_BTN_BOTTOM;
            ESP_LOGI(TAG, "event=%d stable=released", *event);
            return true;
        }
    }
    if (s_stable == 2 && !s_back_emitted
        && now - s_ok_pressed_at >= HAUNTED_BUTTON_BACK_HOLD_MS * 1000LL) {
        s_back_emitted = true;
        *event = HAUNTED_BTN_BOTTOM_LONG;
        ESP_LOGI(TAG, "event=%d stable=2 long", *event);
        return true;
    }
    return false;
}
