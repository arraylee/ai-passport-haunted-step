#include "haunted/app_policy.h"

haunted_command_t haunted_app_map_button(haunted_button_event_t event)
{
    switch (event) {
    case HAUNTED_BTN_TOP: return HAUNTED_CMD_TOP;
    case HAUNTED_BTN_MIDDLE: return HAUNTED_CMD_MIDDLE;
    case HAUNTED_BTN_BOTTOM: return HAUNTED_CMD_BOTTOM;
    case HAUNTED_BTN_BOTTOM_LONG: return HAUNTED_CMD_BOTTOM_LONG;
    }
    return HAUNTED_CMD_BOTTOM_LONG;
}

bool haunted_app_accept_wake_event(bool woke_from_sleep, bool first_event_consumed)
{
    return !woke_from_sleep || first_event_consumed;
}

bool haunted_app_should_auto_sleep(haunted_phase_t phase, int64_t idle_us)
{
    (void)phase;
    (void)idle_us;
    return false;
}
