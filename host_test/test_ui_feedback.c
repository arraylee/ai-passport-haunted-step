#include "haunted/ui_feedback.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    haunted_ui_feedback_plan_t plan = haunted_ui_feedback_plan(
        HAUNTED_PHASE_EVENT, HAUNTED_EVENT_MONSTER,
        HAUNTED_PHASE_READY, true);
    assert(plan.kind == HAUNTED_UI_FEEDBACK_JUMP_GHOST);
    assert(plan.duration_ms == 520);
    assert(plan.luigi_peak_y == -26);
    assert(plan.event_end_x == 44);
    assert(!plan.uses_layer_transform);

    plan = haunted_ui_feedback_plan(
        HAUNTED_PHASE_EVENT, HAUNTED_EVENT_COINS,
        HAUNTED_PHASE_READY, true);
    assert(plan.kind == HAUNTED_UI_FEEDBACK_VACUUM_COINS);
    assert(plan.duration_ms == 480);
    assert(plan.event_end_x == -60);
    assert(!plan.uses_layer_transform);

    plan = haunted_ui_feedback_plan(
        HAUNTED_PHASE_EVENT, HAUNTED_EVENT_DIRT,
        HAUNTED_PHASE_READY, true);
    assert(plan.kind == HAUNTED_UI_FEEDBACK_BLOW_DIRT);
    assert(plan.duration_ms == 520);
    assert(plan.event_end_x == 38);
    assert(!plan.uses_layer_transform);

    plan = haunted_ui_feedback_plan(
        HAUNTED_PHASE_EVENT, HAUNTED_EVENT_COINS,
        HAUNTED_PHASE_DEAD, false);
    assert(plan.kind == HAUNTED_UI_FEEDBACK_NONE);

    puts("ui feedback contract passed");
    return 0;
}
