#include "haunted/board_contract.h"

haunted_board_contract_t haunted_board_contract_default(void)
{
    return (haunted_board_contract_t){
        .lcd_w = 240,
        .lcd_h = 320,
        .lcd_mosi = 9,
        .lcd_sclk = 8,
        .lcd_cs = 1,
        .lcd_dc = 20,
        .lcd_rst = -1,
        .lcd_bl = 21,
        .lcd_pclk_hz = 80000000,
        .lcd_buffer_lines = 20,
        .lcd_double_buffer = false,
        .btn_adc_channel = 0,
        .btn_wakeup_gpio = 0,
        .i2c_sda = 10,
        .i2c_scl = 7,
        .i2s_mclk = 6,
        .i2s_bclk = 5,
        .i2s_ws = 3,
        .i2s_dout = 2,
        .i2s_din = 4,
        .pa_ctrl = -1,
    };
}

size_t haunted_board_display_buffer_pixels(const haunted_board_contract_t *board)
{
    if (board == NULL) {
        return 0;
    }
    return (size_t)board->lcd_w * board->lcd_buffer_lines;
}

bool haunted_board_uses_double_buffer(const haunted_board_contract_t *board)
{
    return board != NULL && board->lcd_double_buffer;
}
