#pragma once

#include <stdint.h>

typedef struct {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} haunted_rect_t;

typedef struct {
    haunted_rect_t safe;
    haunted_rect_t hud;
    haunted_rect_t luigi;
    haunted_rect_t event;
    haunted_rect_t prompt;
    haunted_rect_t modal;
} haunted_ui_layout_t;

haunted_ui_layout_t haunted_ui_layout_make(void);
