#pragma once

#include "haunted/game.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HAUNTED_UI_FEEDBACK_NONE = 0,
    HAUNTED_UI_FEEDBACK_JUMP_GHOST,
    HAUNTED_UI_FEEDBACK_VACUUM_COINS,
    HAUNTED_UI_FEEDBACK_BLOW_DIRT,
} haunted_ui_feedback_kind_t;

typedef struct {
    haunted_ui_feedback_kind_t kind;
    uint16_t duration_ms;
    int16_t luigi_peak_y;
    int16_t event_end_x;
    bool uses_layer_transform;
} haunted_ui_feedback_plan_t;

haunted_ui_feedback_plan_t haunted_ui_feedback_plan(
    haunted_phase_t previous_phase,
    haunted_event_t previous_event,
    haunted_phase_t current_phase,
    bool command_succeeded);
