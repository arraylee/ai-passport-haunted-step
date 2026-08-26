#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HAUNTED_PHASE_TITLE = 0,
    HAUNTED_PHASE_READY,
    HAUNTED_PHASE_EVENT,
    HAUNTED_PHASE_DEAD,
    HAUNTED_PHASE_SHOP,
    HAUNTED_PHASE_SUMMARY,
} haunted_phase_t;

typedef enum {
    HAUNTED_EVENT_NONE = 0,
    HAUNTED_EVENT_MONSTER,
    HAUNTED_EVENT_DIRT,
    HAUNTED_EVENT_COINS,
} haunted_event_t;

typedef enum {
    HAUNTED_CMD_TOP = 0,
    HAUNTED_CMD_MIDDLE,
    HAUNTED_CMD_BOTTOM,
    HAUNTED_CMD_BOTTOM_LONG,
} haunted_command_t;

typedef enum {
    HAUNTED_DEATH_CONTINUE = 0,
    HAUNTED_DEATH_SHOP,
    HAUNTED_DEATH_END,
} haunted_death_choice_t;

typedef struct {
    uint32_t coins;
    uint32_t bones;
    uint32_t high_score;
} haunted_persistent_t;

typedef struct {
    haunted_phase_t phase;
    haunted_event_t event;
    haunted_death_choice_t death_choice;
    haunted_persistent_t persistent;
    uint32_t score;
    uint32_t steps;
    uint32_t shop_quantity;
    uint32_t rng_state;
    haunted_event_t forced_event;
    haunted_event_t previous_event;
    uint8_t consecutive_events;
    bool last_command_succeeded;
    bool persistent_changed;
} haunted_game_t;

typedef struct {
    haunted_phase_t phase;
    haunted_event_t event;
    haunted_death_choice_t death_choice;
    haunted_persistent_t persistent;
    uint32_t score;
    uint32_t steps;
    uint32_t shop_quantity;
    uint32_t shop_max_quantity;
    bool last_command_succeeded;
} haunted_snapshot_t;

void haunted_game_init(haunted_game_t *game, const haunted_persistent_t *saved, uint32_t seed);
void haunted_game_set_next_event(haunted_game_t *game, haunted_event_t event);
void haunted_game_command(haunted_game_t *game, haunted_command_t command);
haunted_snapshot_t haunted_game_snapshot(const haunted_game_t *game);
