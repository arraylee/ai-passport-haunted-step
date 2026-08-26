#include "haunted/game.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>

static haunted_game_t new_game(uint32_t coins, uint32_t bones, uint32_t high_score)
{
    haunted_game_t game;
    haunted_persistent_t saved = {coins, bones, high_score};
    haunted_game_init(&game, &saved, 1234);
    return game;
}

static void start(haunted_game_t *game)
{
    haunted_game_command(game, HAUNTED_CMD_BOTTOM);
    assert(game->phase == HAUNTED_PHASE_READY);
}

static void encounter(haunted_game_t *game, haunted_event_t event)
{
    haunted_game_set_next_event(game, event);
    haunted_game_command(game, HAUNTED_CMD_BOTTOM);
    assert(game->phase == HAUNTED_PHASE_EVENT);
    assert(game->event == event);
}

static void test_new_game_ensures_two_bones_without_overwriting_more(void)
{
    haunted_game_t low = new_game(4, 0, 0);
    start(&low);
    assert(low.persistent.bones == 2);
    assert(low.persistent.coins == 4);

    haunted_game_t high = new_game(4, 5, 0);
    start(&high);
    assert(high.persistent.bones == 5);
}

static void test_correct_actions_each_award_one_coin(void)
{
    haunted_game_t game = new_game(0, 2, 0);
    start(&game);
    const haunted_event_t events[] = {
        HAUNTED_EVENT_MONSTER, HAUNTED_EVENT_DIRT, HAUNTED_EVENT_COINS,
    };
    const haunted_command_t commands[] = {
        HAUNTED_CMD_BOTTOM, HAUNTED_CMD_MIDDLE, HAUNTED_CMD_TOP,
    };
    for (unsigned i = 0; i < 3; ++i) {
        encounter(&game, events[i]);
        haunted_game_command(&game, commands[i]);
        assert(game.phase == HAUNTED_PHASE_READY);
        assert(game.event == HAUNTED_EVENT_NONE);
        assert(game.persistent.coins == i + 1);
        assert(game.score == i + 1);
    }
}

static void test_any_wrong_action_dies(void)
{
    const haunted_event_t events[] = {
        HAUNTED_EVENT_MONSTER, HAUNTED_EVENT_DIRT, HAUNTED_EVENT_COINS,
    };
    const haunted_command_t wrong[] = {
        HAUNTED_CMD_TOP, HAUNTED_CMD_BOTTOM, HAUNTED_CMD_MIDDLE,
    };
    for (unsigned i = 0; i < 3; ++i) {
        haunted_game_t game = new_game(0, 2, 0);
        start(&game);
        encounter(&game, events[i]);
        haunted_game_command(&game, wrong[i]);
        assert(game.phase == HAUNTED_PHASE_DEAD);
        assert(game.death_choice == HAUNTED_DEATH_CONTINUE);
        assert(game.persistent.bones == 2);
    }
}

static void test_continue_consumes_one_bone_and_skips_event(void)
{
    haunted_game_t game = new_game(0, 3, 0);
    start(&game);
    encounter(&game, HAUNTED_EVENT_MONSTER);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    haunted_game_command(&game, HAUNTED_CMD_BOTTOM);
    assert(game.phase == HAUNTED_PHASE_READY);
    assert(game.event == HAUNTED_EVENT_NONE);
    assert(game.persistent.bones == 2);
}

static void test_end_does_not_consume_bone_and_updates_high_score(void)
{
    haunted_game_t game = new_game(0, 2, 0);
    start(&game);
    game.score = 7;
    encounter(&game, HAUNTED_EVENT_DIRT);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    haunted_game_command(&game, HAUNTED_CMD_MIDDLE);
    assert(game.death_choice == HAUNTED_DEATH_SHOP);
    haunted_game_command(&game, HAUNTED_CMD_MIDDLE);
    assert(game.death_choice == HAUNTED_DEATH_END);
    haunted_game_command(&game, HAUNTED_CMD_BOTTOM);
    assert(game.phase == HAUNTED_PHASE_SUMMARY);
    assert(game.persistent.bones == 2);
    assert(game.persistent.high_score == 7);
}

static void test_shop_defaults_to_one_and_supports_multiple_bones(void)
{
    haunted_game_t game = new_game(8, 0, 0);
    start(&game);
    encounter(&game, HAUNTED_EVENT_COINS);
    haunted_game_command(&game, HAUNTED_CMD_MIDDLE);
    haunted_game_command(&game, HAUNTED_CMD_MIDDLE);
    haunted_game_command(&game, HAUNTED_CMD_BOTTOM);
    assert(game.phase == HAUNTED_PHASE_SHOP);
    assert(game.shop_quantity == 1);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    assert(game.shop_quantity == 3);
    haunted_game_command(&game, HAUNTED_CMD_BOTTOM);
    assert(game.phase == HAUNTED_PHASE_DEAD);
    assert(game.persistent.coins == 2);
    assert(game.persistent.bones == 5);
}

static void test_shop_quantity_is_bounded_and_long_bottom_returns(void)
{
    haunted_game_t game = new_game(4, 2, 0);
    start(&game);
    encounter(&game, HAUNTED_EVENT_MONSTER);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    haunted_game_command(&game, HAUNTED_CMD_MIDDLE);
    haunted_game_command(&game, HAUNTED_CMD_BOTTOM);
    haunted_game_command(&game, HAUNTED_CMD_MIDDLE);
    assert(game.shop_quantity == 1);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    haunted_game_command(&game, HAUNTED_CMD_TOP);
    assert(game.shop_quantity == 2);
    haunted_game_command(&game, HAUNTED_CMD_BOTTOM_LONG);
    assert(game.phase == HAUNTED_PHASE_DEAD);
}

static void test_generated_events_never_repeat_more_than_twice(void)
{
    haunted_game_t game = new_game(0, 2, 0);
    start(&game);
    haunted_event_t last = HAUNTED_EVENT_NONE;
    unsigned run = 0;
    for (unsigned i = 0; i < 200; ++i) {
        haunted_game_command(&game, HAUNTED_CMD_BOTTOM);
        assert(game.phase == HAUNTED_PHASE_EVENT);
        if (game.event == last) {
            run++;
        } else {
            last = game.event;
            run = 1;
        }
        assert(run <= 2);
        haunted_command_t correct = game.event == HAUNTED_EVENT_MONSTER ? HAUNTED_CMD_BOTTOM
            : game.event == HAUNTED_EVENT_DIRT ? HAUNTED_CMD_MIDDLE : HAUNTED_CMD_TOP;
        haunted_game_command(&game, correct);
    }
}

int main(void)
{
    test_new_game_ensures_two_bones_without_overwriting_more();
    test_correct_actions_each_award_one_coin();
    test_any_wrong_action_dies();
    test_continue_consumes_one_bone_and_skips_event();
    test_end_does_not_consume_bone_and_updates_high_score();
    test_shop_defaults_to_one_and_supports_multiple_bones();
    test_shop_quantity_is_bounded_and_long_bottom_returns();
    test_generated_events_never_repeat_more_than_twice();
    puts("game tests passed");
    return 0;
}
