#include "haunted/platform.h"

#include "haunted/board_contract.h"
#include "platform_internal.h"

#include "driver/gpio.h"
#include "esp_sleep.h"

void haunted_platform_enter_deep_sleep(void)
{
    const haunted_board_contract_t board = haunted_board_contract_default();
    const gpio_config_t input = {
        .pin_bit_mask = 1ULL << board.btn_wakeup_gpio,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&input);
    if (gpio_get_level(board.btn_wakeup_gpio) == 0) {
        return;
    }
    esp_deep_sleep_enable_gpio_wakeup(
        1ULL << board.btn_wakeup_gpio, ESP_GPIO_WAKEUP_GPIO_LOW);
    haunted_display_set_backlight(0);
    esp_deep_sleep_start();
}
