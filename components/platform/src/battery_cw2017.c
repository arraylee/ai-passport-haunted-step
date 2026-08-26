#include "platform_internal.h"

#include "haunted/board_config.h"
#include "cw2017_profiles.h"

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "haunted_battery";

#define CW2017_ADDRESS 0x63
#define CW_REG_VERSION 0x00
#define CW_REG_SOC 0x04
#define CW_REG_CONFIG 0x08
#define CW_REG_ALERT 0x0B
#define CW_REG_PROFILE 0x10

static i2c_master_dev_handle_t s_device;
static int s_last_percent = HAUNTED_BATTERY_VIRTUAL_PERCENT;

static bool read_register(uint8_t reg, uint8_t *bytes, size_t length)
{
    return s_device != NULL
        && i2c_master_transmit_receive(
            s_device, &reg, 1, bytes, length, 100) == ESP_OK;
}

static bool write_register(uint8_t reg, uint8_t value)
{
    const uint8_t bytes[2] = {reg, value};
    return s_device != NULL
        && i2c_master_transmit(s_device, bytes, sizeof(bytes), 100) == ESP_OK;
}

static bool profile_matches(void)
{
    uint8_t alert = 0;
    if (!read_register(CW_REG_ALERT, &alert, 1) || (alert & 0x80) == 0) {
        return false;
    }
    for (size_t index = 0; index < HAUNTED_CW2017_PROFILE_LENGTH; ++index) {
        uint8_t current = 0;
        if (!read_register((uint8_t)(CW_REG_PROFILE + index), &current, 1)
            || current != HAUNTED_CW2017_PROFILE_4V2_520MAH[index]) {
            return false;
        }
    }
    return true;
}

static bool write_profile(void)
{
    if (!write_register(CW_REG_CONFIG, 0x30)) {
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(30));
    for (size_t index = 0; index < HAUNTED_CW2017_PROFILE_LENGTH; ++index) {
        if (!write_register(
                (uint8_t)(CW_REG_PROFILE + index),
                HAUNTED_CW2017_PROFILE_4V2_520MAH[index])) {
            return false;
        }
    }
    if (!write_register(CW_REG_CONFIG, 0x00)) {
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(30));
    uint8_t alert = 0;
    return read_register(CW_REG_ALERT, &alert, 1)
        && write_register(CW_REG_ALERT, alert | 0x80);
}

bool haunted_battery_init(const haunted_board_contract_t *board)
{
    if (board == NULL) {
        return false;
    }
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_master_get_bus_handle(I2C_NUM_0, &bus) != ESP_OK || bus == NULL) {
        const i2c_master_bus_config_t bus_config = {
            .i2c_port = I2C_NUM_0,
            .sda_io_num = board->i2c_sda,
            .scl_io_num = board->i2c_scl,
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .flags.enable_internal_pullup = true,
        };
        if (i2c_new_master_bus(&bus_config, &bus) != ESP_OK) {
            return false;
        }
    }
    const i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = CW2017_ADDRESS,
        .scl_speed_hz = 100000,
    };
    if (i2c_master_bus_add_device(bus, &device_config, &s_device) != ESP_OK) {
        s_device = NULL;
        return false;
    }
    uint8_t version = 0;
    if (!read_register(CW_REG_VERSION, &version, 1)) {
        i2c_master_bus_rm_device(s_device);
        s_device = NULL;
        ESP_LOGW(TAG, "CW2017 not detected, using virtual battery");
        return false;
    }
    if (HAUNTED_CW2017_WRITE_PROFILE && !profile_matches() && !write_profile()) {
        ESP_LOGW(TAG, "CW2017 profile update failed");
    }
    for (int attempt = 0; attempt < 40; ++attempt) {
        uint8_t percent = 0;
        if (read_register(CW_REG_SOC, &percent, 1) && percent <= 100) {
            s_last_percent = percent;
            ESP_LOGI(TAG, "CW2017 v0x%02x ready: %d%%", version, percent);
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    ESP_LOGW(TAG, "CW2017 SOC pending, using last value");
    return true;
}

int haunted_battery_percent(void)
{
    uint8_t percent = 0;
    if (read_register(CW_REG_SOC, &percent, 1) && percent <= 100) {
        s_last_percent = percent;
    }
    return s_last_percent;
}
