#include "haunted/ui_feedback.h"

haunted_ui_feedback_plan_t haunted_ui_feedback_plan(
    haunted_phase_t previous_phase,
    haunted_event_t previous_event,
    haunted_phase_t current_phase,
    bool command_succeeded)
{
    haunted_ui_feedback_plan_t plan = {0};
    if (!command_succeeded || previous_phase != HAUNTED_PHASE_EVENT
        || current_phase != HAUNTED_PHASE_READY) {
        return plan;
    }
    switch (previous_event) {
    case HAUNTED_EVENT_MONSTER:
        plan.kind = HAUNTED_UI_FEEDBACK_JUMP_GHOST;
        plan.duration_ms = 520;
        plan.luigi_peak_y = -26;
        plan.event_end_x = 44;
        break;
    case HAUNTED_EVENT_COINS:
        plan.kind = HAUNTED_UI_FEEDBACK_VACUUM_COINS;
        plan.duration_ms = 480;
        plan.event_end_x = -60;
        break;
    case HAUNTED_EVENT_DIRT:
        plan.kind = HAUNTED_UI_FEEDBACK_BLOW_DIRT;
        plan.duration_ms = 520;
        plan.event_end_x = 38;
        break;
    default:
        break;
    }
    return plan;
}
