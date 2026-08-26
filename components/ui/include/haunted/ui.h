#pragma once

#include "haunted/game.h"

#include <stdbool.h>

bool haunted_ui_init(void);
void haunted_ui_render(const haunted_snapshot_t *snapshot, int battery_percent);
