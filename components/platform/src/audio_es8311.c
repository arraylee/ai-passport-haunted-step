#include "platform_internal.h"

#include "haunted/board_config.h"

#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "es8311_codec.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_log.h"

static const char *TAG = "haunted_audio";
static esp_codec_dev_handle_t s_codec;
static i2s_chan_handle_t s_tx;
static i2s_chan_handle_t s_rx;

static bool init_i2s(const haunted_board_contract_t *board)
{
    const i2s_chan_config_t channel_config = {
        .id = I2S_NUM_0,
        .role = I2S_ROLE_MASTER,
        .dma_desc_num = 6,
        .dma_frame_num = 240,
        .auto_clear_after_cb = true,
        .auto_clear_before_cb = false,
        .intr_priority = 0,
    };
    if (i2s_new_channel(&channel_config, &s_tx, &s_rx) != ESP_OK) {
        return false;
    }
    const i2s_std_config_t standard = {
        .clk_cfg = {
            .sample_rate_hz = HAUNTED_AUDIO_SAMPLE_RATE,
            .clk_src = I2S_CLK_SRC_DEFAULT,
            .ext_clk_freq_hz = 0,
            .mclk_multiple = I2S_MCLK_MULTIPLE_256,
        },
        .slot_cfg = {
            .data_bit_width = I2S_DATA_BIT_WIDTH_16BIT,
            .slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO,
            .slot_mode = I2S_SLOT_MODE_STEREO,
            .slot_mask = I2S_STD_SLOT_BOTH,
            .ws_width = I2S_DATA_BIT_WIDTH_16BIT,
            .ws_pol = false,
            .bit_shift = true,
            .left_align = true,
            .big_endian = false,
            .bit_order_lsb = false,
        },
        .gpio_cfg = {
            .mclk = board->i2s_mclk,
            .bclk = board->i2s_bclk,
            .ws = board->i2s_ws,
            .dout = board->i2s_dout,
            .din = board->i2s_din,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    if (i2s_channel_init_std_mode(s_tx, &standard) != ESP_OK
        || i2s_channel_init_std_mode(s_rx, &standard) != ESP_OK) {
        return false;
    }
    i2s_channel_enable(s_tx);
    i2s_channel_enable(s_rx);
    return true;
}

bool haunted_audio_init(const haunted_board_contract_t *board)
{
    if (board == NULL) {
        return false;
    }
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = board->i2c_sda,
        .scl_io_num = board->i2c_scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bus_config, &bus) != ESP_OK || bus == NULL) {
        ESP_LOGE(TAG, "I2C bus init failed");
        return false;
    }
    const audio_codec_ctrl_if_t *control = audio_codec_new_i2c_ctrl(
        &(audio_codec_i2c_cfg_t){
            .port = I2C_NUM_0,
            .addr = ES8311_CODEC_DEFAULT_ADDR,
            .bus_handle = bus,
        });
    if (control == NULL || !init_i2s(board)) {
        return false;
    }
    const audio_codec_data_if_t *data = audio_codec_new_i2s_data(
        &(audio_codec_i2s_cfg_t){
            .port = I2S_NUM_0,
            .tx_handle = s_tx,
            .rx_handle = s_rx,
        });
    const audio_codec_if_t *codec = es8311_codec_new(&(es8311_codec_cfg_t){
        .ctrl_if = control,
        .gpio_if = audio_codec_new_gpio(),
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH,
        .pa_pin = board->pa_ctrl,
        .pa_reverted = false,
        .master_mode = false,
        .use_mclk = true,
        .hw_gain = {
            .pa_voltage = 5.0f,
            .codec_dac_voltage = 3.3f,
        },
        .no_dac_ref = true,
    });
    if (data == NULL || codec == NULL) {
        return false;
    }
    s_codec = esp_codec_dev_new(&(esp_codec_dev_cfg_t){
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT,
        .codec_if = codec,
        .data_if = data,
    });
    esp_codec_dev_sample_info_t format = {
        .bits_per_sample = 16,
        .channel = 1,
        .channel_mask = ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0),
        .sample_rate = HAUNTED_AUDIO_SAMPLE_RATE,
        .mclk_multiple = 0,
    };
    if (s_codec == NULL || esp_codec_dev_open(s_codec, &format) != 0) {
        s_codec = NULL;
        ESP_LOGE(TAG, "ES8311 open failed");
        return false;
    }
    esp_codec_dev_set_out_vol(s_codec, HAUNTED_AUDIO_VOLUME_PERCENT);
    ESP_LOGI(TAG, "ES8311 ready at 16 kHz mono");
    return true;
}

bool haunted_audio_write_pcm(const int16_t *samples, size_t sample_count)
{
    return s_codec != NULL && samples != NULL && sample_count != 0
        && esp_codec_dev_write(
            s_codec, (void *)samples, sample_count * sizeof(*samples)) == 0;
}
