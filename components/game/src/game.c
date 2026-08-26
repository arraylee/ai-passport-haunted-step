#include "haunted/game.h"

#include <limits.h>
#include <string.h>

#define COINS_PER_BONE 2u

static uint32_t add_saturated(uint32_t value, uint32_t increment)
{
    return UINT32_MAX - value < increment ? UINT32_MAX : value + increment;
}

static void start_round(haunted_game_t *game)
{
    if (game->persistent.bones < 2u) {
        game->persistent.bones = 2u;
        game->persistent_changed = true;
    }
    game->phase = HAUNTED_PHASE_READY;
    game->event = HAUNTED_EVENT_NONE;
    game->score = 0;
    game->steps = 0;
    game->death_choice = HAUNTED_DEATH_CONTINUE;
    game->shop_quantity = 1;
    game->last_command_succeeded = true;
}

static uint32_t next_random(haunted_game_t *game)
{
    uint32_t x = game->rng_state ? game->rng_state : 0x6d2b79f5u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    game->rng_state = x;
    return x;
}

static haunted_event_t choose_event(haunted_game_t *game)
{
    haunted_event_t event = game->forced_event;
    game->forced_event = HAUNTED_EVENT_NONE;
    if (event == HAUNTED_EVENT_NONE) {
        event = (haunted_event_t)(HAUNTED_EVENT_MONSTER + (next_random(game) % 3u));
    }
    if (event == game->previous_event && game->consecutive_events >= 2u) {
        event = (haunted_event_t)(HAUNTED_EVENT_MONSTER + (event % 3u));
    }
    if (event == game->previous_event) {
        game->consecutive_events++;
    } else {
        game->previous_event = event;
        game->consecutive_events = 1;
    }
    return event;
}

static haunted_command_t required_command(haunted_event_t event)
{
    switch (event) {
    case HAUNTED_EVENT_MONSTER: return HAUNTED_CMD_BOTTOM;
    case HAUNTED_EVENT_DIRT: return HAUNTED_CMD_MIDDLE;
    case HAUNTED_EVENT_COINS: return HAUNTED_CMD_TOP;
    default: return HAUNTED_CMD_BOTTOM_LONG;
    }
}

static void handle_event(haunted_game_t *game, haunted_command_t command)
{
    if (command != required_command(game->event)) {
        game->phase = HAUNTED_PHASE_DEAD;
        game->death_choice = HAUNTED_DEATH_CONTINUE;
        game->last_command_succeeded = false;
        return;
    }
    game->persistent.coins = add_saturated(game->persistent.coins, 1u);
    game->score = add_saturated(game->score, 1u);
    game->persistent_changed = true;
    game->event = HAUNTED_EVENT_NONE;
    game->phase = HAUNTED_PHASE_READY;
    game->last_command_succeeded = true;
}

static void finish_round(haunted_game_t *game)
{
    if (game->score > game->persistent.high_score) {
        game->persistent.high_score = game->score;
        game->persistent_changed = true;
    }
    game->phase = HAUNTED_PHASE_SUMMARY;
    game->event = HAUNTED_EVENT_NONE;
    game->last_command_succeeded = true;
}

static void confirm_death_choice(haunted_game_t *game)
{
    switch (game->death_choice) {
    case HAUNTED_DEATH_CONTINUE:
        if (game->persistent.bones == 0u) {
            game->last_command_succeeded = false;
            return;
        }
        game->persistent.bones--;
        game->persistent_changed = true;
        game->event = HAUNTED_EVENT_NONE;
        game->phase = HAUNTED_PHASE_READY;
        game->last_command_succeeded = true;
        break;
    case HAUNTED_DEATH_SHOP:
        game->shop_quantity = 1u;
        game->phase = HAUNTED_PHASE_SHOP;
        game->last_command_succeeded = true;
        break;
    case HAUNTED_DEATH_END:
        finish_round(game);
        break;
    }
}

static uint32_t max_shop_quantity(const haunted_game_t *game)
{
    return game->persistent.coins / COINS_PER_BONE;
}

static void handle_shop(haunted_game_t *game, haunted_command_t command)
{
    const uint32_t maximum = max_shop_quantity(game);
    if (command == HAUNTED_CMD_BOTTOM_LONG) {
        game->phase = HAUNTED_PHASE_DEAD;
        game->death_choice = HAUNTED_DEATH_CONTINUE;
        game->last_command_succeeded = true;
    } else if (command == HAUNTED_CMD_TOP) {
        if (game->shop_quantity < maximum) {
            game->shop_quantity++;
            game->last_command_succeeded = true;
        } else {
            game->last_command_succeeded = false;
        }
    } else if (command == HAUNTED_CMD_MIDDLE) {
        if (game->shop_quantity > 1u) {
            game->shop_quantity--;
            game->last_command_succeeded = true;
        } else {
            game->last_command_succeeded = false;
        }
    } else if (command == HAUNTED_CMD_BOTTOM) {
        if (maximum == 0u || game->shop_quantity > maximum) {
            game->last_command_succeeded = false;
            return;
        }
        const uint32_t cost = game->shop_quantity * COINS_PER_BONE;
        game->persistent.coins -= cost;
        game->persistent.bones = add_saturated(game->persistent.bones, game->shop_quantity);
        game->persistent_changed = true;
        game->phase = HAUNTED_PHASE_DEAD;
        game->death_choice = HAUNTED_DEATH_CONTINUE;
        game->last_command_succeeded = true;
    }
}

void haunted_game_init(haunted_game_t *game, const haunted_persistent_t *saved, uint32_t seed)
{
    if (!game) return;
    memset(game, 0, sizeof(*game));
    if (saved) game->persistent = *saved;
    game->phase = HAUNTED_PHASE_TITLE;
    game->death_choice = HAUNTED_DEATH_CONTINUE;
    game->shop_quantity = 1u;
    game->rng_state = seed;
}

void haunted_game_set_next_event(haunted_game_t *game, haunted_event_t event)
{
    if (!game) return;
    if (event >= HAUNTED_EVENT_MONSTER && event <= HAUNTED_EVENT_COINS) {
        game->forced_event = event;
    }
}

void haunted_game_command(haunted_game_t *game, haunted_command_t command)
{
    if (!game) return;
    game->last_command_succeeded = false;
    switch (game->phase) {
    case HAUNTED_PHASE_TITLE:
    case HAUNTED_PHASE_SUMMARY:
        if (command == HAUNTED_CMD_BOTTOM) start_round(game);
        break;
    case HAUNTED_PHASE_READY:
        if (command == HAUNTED_CMD_BOTTOM) {
            game->steps = add_saturated(game->steps, 1u);
            game->event = choose_event(game);
            game->phase = HAUNTED_PHASE_EVENT;
            game->last_command_succeeded = true;
        }
        break;
    case HAUNTED_PHASE_EVENT:
        handle_event(game, command);
        break;
    case HAUNTED_PHASE_DEAD:
        if (command == HAUNTED_CMD_TOP) {
            game->death_choice = game->death_choice == HAUNTED_DEATH_CONTINUE
                ? HAUNTED_DEATH_END : (haunted_death_choice_t)(game->death_choice - 1);
            game->last_command_succeeded = true;
        } else if (command == HAUNTED_CMD_MIDDLE) {
            game->death_choice = game->death_choice == HAUNTED_DEATH_END
                ? HAUNTED_DEATH_CONTINUE : (haunted_death_choice_t)(game->death_choice + 1);
            game->last_command_succeeded = true;
        } else if (command == HAUNTED_CMD_BOTTOM) {
            confirm_death_choice(game);
        }
        break;
    case HAUNTED_PHASE_SHOP:
        handle_shop(game, command);
        break;
    }
}

haunted_snapshot_t haunted_game_snapshot(const haunted_game_t *game)
{
    haunted_snapshot_t snapshot = {0};
    if (!game) return snapshot;
    snapshot.phase = game->phase;
    snapshot.event = game->event;
    snapshot.death_choice = game->death_choice;
    snapshot.persistent = game->persistent;
    snapshot.score = game->score;
    snapshot.steps = game->steps;
    snapshot.shop_quantity = game->shop_quantity;
    snapshot.shop_max_quantity = max_shop_quantity(game);
    snapshot.last_command_succeeded = game->last_command_succeeded;
    return snapshot;
}
