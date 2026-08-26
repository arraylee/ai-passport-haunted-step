#include "platform_internal.h"

#include "haunted/board_config.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lvgl_port.h"
#include "lvgl.h"

static lv_display_t *s_display;

bool haunted_lvgl_init(const haunted_board_contract_t *board)
{
    if (board == NULL || haunted_display_panel_handle() == NULL
        || haunted_display_io_handle() == NULL) {
        return false;
    }
    const lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    if (lvgl_port_init(&port_config) != ESP_OK) {
        return false;
    }
    const lvgl_port_display_cfg_t display_config = {
        .panel_handle = (esp_lcd_panel_handle_t)haunted_display_panel_handle(),
        .io_handle = (esp_lcd_panel_io_handle_t)haunted_display_io_handle(),
        .buffer_size = haunted_board_display_buffer_pixels(board),
        .double_buffer = board->lcd_double_buffer,
        .hres = board->lcd_w,
        .vres = board->lcd_h,
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,
        },
    };
    s_display = lvgl_port_add_disp(&display_config);
    if (s_display == NULL) {
        return false;
    }
    if (lvgl_port_lock(0)) {
        lv_obj_t *bottom = lv_layer_bottom();
        lv_obj_set_style_bg_color(bottom, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(bottom, LV_OPA_COVER, 0);
        lvgl_port_unlock();
    }
    return true;
}

bool haunted_lvgl_lock(int timeout_ms)
{
    return s_display != NULL && lvgl_port_lock(timeout_ms);
}

void haunted_lvgl_unlock(void)
{
    lvgl_port_unlock();
}
