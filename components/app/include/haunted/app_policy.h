#pragma once

#include "haunted/game.h"
#include "haunted/input.h"

#include <stdbool.h>
#include <stdint.h>

haunted_command_t haunted_app_map_button(haunted_button_event_t event);
bool haunted_app_accept_wake_event(bool woke_from_sleep, bool first_event_consumed);
bool haunted_app_should_auto_sleep(haunted_phase_t phase, int64_t idle_us);
