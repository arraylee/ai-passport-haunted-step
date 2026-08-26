idf_component_register(
    SRCS
        "src/audio_es8311.c"
        "src/battery_cw2017.c"
        "src/board_contract.c"
        "src/button_adc.c"
        "src/deep_sleep.c"
        "src/display_st7789.c"
        "src/lvgl_setup.c"
        "src/platform.c"
        "src/save_nvs.c"
    INCLUDE_DIRS "include"
    REQUIRES core game driver esp_lcd nvs_flash
    PRIV_REQUIRES
        esp_adc esp_codec_dev esp_driver_i2c esp_driver_i2s esp_hw_support esp_timer
        esp_lvgl_port lvgl)
