#include "haunted/app_policy.h"

#include <assert.h>
#include <stdio.h>

static void test_physical_button_mapping(void)
{
    assert(haunted_app_map_button(HAUNTED_BTN_TOP) == HAUNTED_CMD_TOP);
    assert(haunted_app_map_button(HAUNTED_BTN_MIDDLE) == HAUNTED_CMD_MIDDLE);
    assert(haunted_app_map_button(HAUNTED_BTN_BOTTOM) == HAUNTED_CMD_BOTTOM);
    assert(haunted_app_map_button(HAUNTED_BTN_BOTTOM_LONG) == HAUNTED_CMD_BOTTOM_LONG);
}

static void test_wake_press_is_consumed_once(void)
{
    assert(!haunted_app_accept_wake_event(true, false));
    assert(haunted_app_accept_wake_event(true, true));
    assert(haunted_app_accept_wake_event(false, false));
}

static void test_game_never_enters_automatic_deep_sleep(void)
{
    assert(!haunted_app_should_auto_sleep(HAUNTED_PHASE_TITLE, 120000000LL));
    assert(!haunted_app_should_auto_sleep(HAUNTED_PHASE_READY, 600000000LL));
    assert(!haunted_app_should_auto_sleep(HAUNTED_PHASE_SUMMARY, 3600000000LL));
}

int main(void)
{
    test_physical_button_mapping();
    test_wake_press_is_consumed_once();
    test_game_never_enters_automatic_deep_sleep();
    puts("app policy tests passed");
    return 0;
}
