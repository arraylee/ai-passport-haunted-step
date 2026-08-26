#include "haunted/ui.h"
#include "haunted/ui_feedback.h"
#include "haunted/ui_layout.h"

#include "lvgl.h"

#include <stdio.h>

LV_FONT_DECLARE(haunted_font_16);

#define C_BG 0x071426
#define C_WALL 0x17213D
#define C_FLOOR 0x271E37
#define C_GREEN 0x26B34A
#define C_BLUE 0x1769AA
#define C_GOLD 0xFFD23F
#define C_BONE 0xF4E8CB
#define C_WHITE 0xF7FBFF
#define C_RED 0xD83A52
#define C_BROWN 0x74401F

typedef struct {
    bool ready;
    haunted_phase_t previous_phase;
    haunted_event_t previous_event;
    lv_obj_t *root;
    lv_obj_t *hud;
    lv_obj_t *coin;
    lv_obj_t *bone;
    lv_obj_t *score;
    lv_obj_t *battery;
    lv_obj_t *luigi;
    lv_obj_t *ghost;
    lv_obj_t *coins;
    lv_obj_t *dirt;
    lv_obj_t *gusts[3];
    lv_obj_t *prompt;
    lv_obj_t *toast;
    lv_obj_t *modal;
    lv_obj_t *modal_title;
    lv_obj_t *modal_body;
    lv_obj_t *modal_footer;
} ui_state_t;

static ui_state_t U;

static void hide(lv_obj_t *object, bool hidden);

static void anim_set_opa(void *object, int32_t value)
{
    lv_obj_set_style_opa((lv_obj_t *)object, value, 0);
}

static void hide_after_anim(lv_anim_t *animation)
{
    hide((lv_obj_t *)animation->var, true);
}

static void start_anim(lv_obj_t *object, lv_anim_exec_xcb_t callback,
                       int32_t from, int32_t to, uint32_t duration_ms,
                       uint32_t delay_ms, lv_anim_completed_cb_t completed)
{
    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation, object);
    lv_anim_set_exec_cb(&animation, callback);
    lv_anim_set_values(&animation, from, to);
    lv_anim_set_duration(&animation, duration_ms);
    lv_anim_set_delay(&animation, delay_ms);
    lv_anim_set_path_cb(&animation, lv_anim_path_ease_in_out);
    if (completed) lv_anim_set_completed_cb(&animation, completed);
    lv_anim_start(&animation);
}

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h,
                     uint32_t color, int radius)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, w, h);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(object, 0, 0);
    lv_obj_set_style_radius(object, radius, 0);
    lv_obj_set_style_pad_all(object, 0, 0);
    return object;
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, uint32_t color)
{
    lv_obj_t *object = lv_label_create(parent);
    lv_label_set_text(object, text);
    lv_obj_set_style_text_color(object, lv_color_hex(color), 0);
    return object;
}

static void hide(lv_obj_t *object, bool hidden)
{
    if (hidden) lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
}

static void build_corridor(void)
{
    box(U.root, 0, 0, 240, 320, C_BG, 0);
    box(U.root, 8, 48, 224, 191, C_WALL, 18);
    box(U.root, 8, 220, 224, 92, C_FLOOR, 18);
    lv_obj_t *window = box(U.root, 164, 67, 46, 64, 0x0A1026, 18);
    box(window, 8, 8, 30, 30, 0xD9ECFF, LV_RADIUS_CIRCLE);
    box(window, 22, 5, 18, 34, 0x0A1026, LV_RADIUS_CIRCLE);
    for (int i = 0; i < 4; ++i) {
        box(U.root, 34 + i * 48, 246 + i * 2, 34, 3, 0x473A55, 0);
    }
    lv_obj_t *frame = box(U.root, 24, 72, 52, 64, 0x9C793C, 4);
    box(frame, 5, 5, 42, 54, 0x111A32, 2);
    lv_obj_t *portrait = label(frame, "幽灵", 0xC7D4F5);
    lv_obj_center(portrait);
}

static void build_luigi(void)
{
    haunted_rect_t r = haunted_ui_layout_make().luigi;
    U.luigi = lv_obj_create(U.root);
    lv_obj_remove_flag(U.luigi, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(U.luigi, r.x, r.y);
    lv_obj_set_size(U.luigi, r.w, r.h);
    lv_obj_set_style_bg_opa(U.luigi, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(U.luigi, 0, 0);
    lv_obj_set_style_pad_all(U.luigi, 0, 0);

    box(U.luigi, 6, 48, 22, 48, 0x47515C, 7);
    box(U.luigi, 9, 53, 16, 28, C_GREEN, 5);
    box(U.luigi, 26, 27, 38, 37, 0xF2B98B, 13);
    box(U.luigi, 22, 18, 42, 17, C_GREEN, 10);
    box(U.luigi, 47, 28, 24, 8, C_GREEN, 4);
    lv_obj_t *hat_l = label(U.luigi, "L", C_WHITE);
    lv_obj_set_pos(hat_l, 39, 18);
    box(U.luigi, 53, 39, 7, 8, 0x16130F, 2);
    box(U.luigi, 45, 51, 20, 6, 0x3C2418, 3);
    box(U.luigi, 25, 62, 42, 34, C_GREEN, 9);
    box(U.luigi, 32, 70, 30, 29, C_BLUE, 5);
    box(U.luigi, 22, 66, 11, 25, 0xF2B98B, 5);
    box(U.luigi, 18, 84, 16, 12, C_WHITE, 6);
    box(U.luigi, 36, 96, 13, 23, C_BLUE, 4);
    box(U.luigi, 53, 96, 13, 23, C_BLUE, 4);
    box(U.luigi, 29, 113, 24, 9, 0x5A301C, 4);
    box(U.luigi, 50, 113, 26, 9, 0x5A301C, 4);
    box(U.luigi, 64, 77, 16, 8, 0xAFC0C9, 4);
}

static void build_events(void)
{
    haunted_rect_t r = haunted_ui_layout_make().event;

    U.ghost = lv_obj_create(U.root);
    lv_obj_set_pos(U.ghost, r.x, r.y);
    lv_obj_set_size(U.ghost, r.w, r.h);
    lv_obj_set_style_bg_opa(U.ghost, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(U.ghost, 0, 0);
    lv_obj_set_style_pad_all(U.ghost, 0, 0);
    lv_obj_remove_flag(U.ghost, LV_OBJ_FLAG_SCROLLABLE);
    box(U.ghost, 10, 20, 70, 72, C_WHITE, 30);
    box(U.ghost, 7, 65, 24, 28, C_WHITE, 12);
    box(U.ghost, 56, 65, 24, 28, C_WHITE, 12);
    box(U.ghost, 26, 42, 9, 15, 0x17213D, 5);
    box(U.ghost, 52, 42, 9, 15, 0x17213D, 5);
    box(U.ghost, 38, 65, 14, 10, 0x6B2F59, 6);

    U.coins = lv_obj_create(U.root);
    lv_obj_set_pos(U.coins, r.x, r.y);
    lv_obj_set_size(U.coins, r.w, r.h);
    lv_obj_set_style_bg_opa(U.coins, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(U.coins, 0, 0);
    lv_obj_set_style_pad_all(U.coins, 0, 0);
    lv_obj_remove_flag(U.coins, LV_OBJ_FLAG_SCROLLABLE);
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3 - row; ++col) {
            lv_obj_t *coin = box(U.coins, 15 + col * 24 + row * 12,
                                 65 - row * 22, 22, 22, C_GOLD, LV_RADIUS_CIRCLE);
            lv_obj_set_style_border_width(coin, 3, 0);
            lv_obj_set_style_border_color(coin, lv_color_hex(0xF09918), 0);
        }
    }

    U.dirt = lv_obj_create(U.root);
    lv_obj_set_pos(U.dirt, r.x, r.y);
    lv_obj_set_size(U.dirt, r.w, r.h);
    lv_obj_set_style_bg_opa(U.dirt, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(U.dirt, 0, 0);
    lv_obj_set_style_pad_all(U.dirt, 0, 0);
    lv_obj_remove_flag(U.dirt, LV_OBJ_FLAG_SCROLLABLE);
    box(U.dirt, 6, 86, 78, 12, 0x321923, 7);
    box(U.dirt, 9, 65, 72, 28, 0x59301E, 14);
    box(U.dirt, 13, 50, 35, 35, C_BROWN, 18);
    box(U.dirt, 31, 34, 38, 50, 0x8E542D, 20);
    box(U.dirt, 53, 54, 29, 31, 0x6B3A22, 15);
    box(U.dirt, 22, 66, 12, 7, 0xB7A28B, 4);
    box(U.dirt, 61, 70, 13, 8, 0x8E857D, 4);
    box(U.dirt, 41, 29, 3, 10, 0x456A35, 2);
    lv_obj_t *leaf_left = box(U.dirt, 34, 27, 10, 6, 0x69A84D, 5);
    lv_obj_set_style_transform_rotation(leaf_left, -180, 0);
    lv_obj_t *leaf_right = box(U.dirt, 43, 25, 10, 6, 0x83BE55, 5);
    lv_obj_set_style_transform_rotation(leaf_right, 180, 0);
    box(U.dirt, 18, 57, 7, 5, 0xB68555, LV_RADIUS_CIRCLE);
    box(U.dirt, 49, 47, 6, 5, 0xC09363, LV_RADIUS_CIRCLE);

    for (int i = 0; i < 3; ++i) {
        U.gusts[i] = box(U.root, 101 + i * 8, 184 + i * 10,
                         23 - i * 3, 3, 0xBFE9FF, 2);
        hide(U.gusts[i], true);
    }
}

static void build_hud_and_modal(void)
{
    haunted_ui_layout_t layout = haunted_ui_layout_make();
    U.hud = box(U.root, layout.hud.x, layout.hud.y,
                layout.hud.w, layout.hud.h, 0x0C1830, 10);
    U.coin = label(U.hud, "金币 0", C_GOLD);
    lv_obj_align(U.coin, LV_ALIGN_LEFT_MID, 8, 0);
    U.bone = label(U.hud, "骨头 0", C_BONE);
    lv_obj_align(U.bone, LV_ALIGN_CENTER, 0, 0);
    U.score = label(U.hud, "分 0", C_WHITE);
    lv_obj_align(U.score, LV_ALIGN_RIGHT_MID, -8, 0);

    U.battery = label(U.root, "", 0xA6B8DD);
    lv_obj_align(U.battery, LV_ALIGN_TOP_RIGHT, -18, 47);

    U.prompt = box(U.root, layout.prompt.x, layout.prompt.y,
                   layout.prompt.w, layout.prompt.h, 0x0C1830, 12);
    lv_obj_t *prompt_label = label(U.prompt, "最下：走一步", C_WHITE);
    lv_obj_center(prompt_label);
    lv_obj_set_user_data(U.prompt, prompt_label);

    U.toast = label(U.root, "+1", C_GOLD);
    lv_obj_align(U.toast, LV_ALIGN_CENTER, 0, -88);
    hide(U.toast, true);

    U.modal = box(U.root, layout.modal.x, layout.modal.y,
                  layout.modal.w, layout.modal.h, 0x101A33, 18);
    lv_obj_set_style_border_width(U.modal, 3, 0);
    lv_obj_set_style_border_color(U.modal, lv_color_hex(C_GREEN), 0);
    U.modal_title = label(U.modal, "", C_GOLD);
    lv_obj_align(U.modal_title, LV_ALIGN_TOP_MID, 0, 18);
    U.modal_body = label(U.modal, "", C_WHITE);
    lv_obj_set_style_text_align(U.modal_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(U.modal_body, LV_ALIGN_CENTER, 0, -4);
    U.modal_footer = label(U.modal, "", 0xA6B8DD);
    lv_obj_set_style_text_align(U.modal_footer, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(U.modal_footer, LV_ALIGN_BOTTOM_MID, 0, -18);
}

static void reset_motion_objects(void)
{
    haunted_ui_layout_t layout = haunted_ui_layout_make();
    lv_anim_delete(U.luigi, NULL);
    lv_obj_set_pos(U.luigi, layout.luigi.x, layout.luigi.y);
    lv_obj_t *events[] = {U.ghost, U.coins, U.dirt};
    for (size_t i = 0; i < sizeof(events) / sizeof(events[0]); ++i) {
        lv_anim_delete(events[i], NULL);
        lv_obj_set_pos(events[i], layout.event.x, layout.event.y);
    }
    for (int i = 0; i < 3; ++i) {
        lv_anim_delete(U.gusts[i], NULL);
        lv_obj_set_pos(U.gusts[i], 101 + i * 8, 184 + i * 10);
        lv_obj_set_style_opa(U.gusts[i], LV_OPA_COVER, 0);
        hide(U.gusts[i], true);
    }
}

static void animate_gusts(bool blowing, uint32_t duration_ms)
{
    for (int i = 0; i < 3; ++i) {
        const int32_t start_x = 101 + i * 8;
        const int32_t end_x = start_x + (blowing ? 54 : -36);
        hide(U.gusts[i], false);
        start_anim(U.gusts[i], (lv_anim_exec_xcb_t)lv_obj_set_x,
                   start_x, end_x, duration_ms - i * 45u,
                   i * 30u, hide_after_anim);
        start_anim(U.gusts[i], anim_set_opa,
                   LV_OPA_COVER, LV_OPA_TRANSP,
                   duration_ms - i * 45u, i * 30u, NULL);
    }
}

static void animate_success(haunted_ui_feedback_plan_t plan)
{
    haunted_ui_layout_t layout = haunted_ui_layout_make();
    if (plan.kind == HAUNTED_UI_FEEDBACK_NONE) return;

    hide(U.toast, false);
    lv_obj_set_style_opa(U.toast, LV_OPA_COVER, 0);
    start_anim(U.toast, anim_set_opa, LV_OPA_COVER, LV_OPA_TRANSP,
               650, 120, hide_after_anim);

    if (plan.kind == HAUNTED_UI_FEEDBACK_JUMP_GHOST) {
        hide(U.ghost, false);
        lv_anim_t jump;
        lv_anim_init(&jump);
        lv_anim_set_var(&jump, U.luigi);
        lv_anim_set_exec_cb(&jump, (lv_anim_exec_xcb_t)lv_obj_set_y);
        lv_anim_set_values(&jump, layout.luigi.y,
                           layout.luigi.y + plan.luigi_peak_y);
        lv_anim_set_duration(&jump, plan.duration_ms / 2u);
        lv_anim_set_reverse_duration(&jump, plan.duration_ms / 2u);
        lv_anim_set_path_cb(&jump, lv_anim_path_ease_in_out);
        lv_anim_start(&jump);
        start_anim(U.ghost, (lv_anim_exec_xcb_t)lv_obj_set_x,
                   layout.event.x, layout.event.x + plan.event_end_x,
                   plan.duration_ms, 0, hide_after_anim);
    } else if (plan.kind == HAUNTED_UI_FEEDBACK_VACUUM_COINS) {
        hide(U.coins, false);
        animate_gusts(false, plan.duration_ms);
        start_anim(U.coins, (lv_anim_exec_xcb_t)lv_obj_set_x,
                   layout.event.x, layout.event.x + plan.event_end_x,
                   plan.duration_ms, 0, hide_after_anim);
    } else if (plan.kind == HAUNTED_UI_FEEDBACK_BLOW_DIRT) {
        hide(U.dirt, false);
        animate_gusts(true, plan.duration_ms);
        start_anim(U.dirt, (lv_anim_exec_xcb_t)lv_obj_set_x,
                   layout.event.x, layout.event.x + plan.event_end_x,
                   plan.duration_ms, 0, hide_after_anim);
    }
}

bool haunted_ui_init(void)
{
    U = (ui_state_t){0};
    U.root = lv_screen_active();
    lv_obj_clean(U.root);
    lv_obj_remove_flag(U.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(U.root, lv_color_hex(C_BG), 0);
    lv_obj_set_style_bg_opa(U.root, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(U.root, &haunted_font_16, 0);
    build_corridor();
    build_luigi();
    build_events();
    build_hud_and_modal();
    U.ready = true;
    U.previous_phase = HAUNTED_PHASE_TITLE;
    return true;
}

static const char *death_body(const haunted_snapshot_t *snapshot)
{
    static char text[160];
    const char *a = snapshot->death_choice == HAUNTED_DEATH_CONTINUE ? ">" : " ";
    const char *b = snapshot->death_choice == HAUNTED_DEATH_SHOP ? ">" : " ";
    const char *c = snapshot->death_choice == HAUNTED_DEATH_END ? ">" : " ";
    snprintf(text, sizeof(text),
        "%s 用1根骨头继续\n\n%s 骨头商店\n\n%s 结束这局", a, b, c);
    return text;
}

void haunted_ui_render(const haunted_snapshot_t *snapshot, int battery_percent)
{
    if (!U.ready || !snapshot) return;
    const haunted_ui_feedback_plan_t feedback_plan = haunted_ui_feedback_plan(
        U.previous_phase, U.previous_event, snapshot->phase,
        snapshot->last_command_succeeded);
    if (snapshot->phase == HAUNTED_PHASE_EVENT) reset_motion_objects();
    lv_label_set_text_fmt(U.coin, "金币 %lu", (unsigned long)snapshot->persistent.coins);
    lv_label_set_text_fmt(U.bone, "骨头 %lu", (unsigned long)snapshot->persistent.bones);
    lv_label_set_text_fmt(U.score, "分 %lu", (unsigned long)snapshot->score);
    lv_label_set_text_fmt(U.battery, "%d%%", battery_percent);

    hide(U.ghost, snapshot->phase != HAUNTED_PHASE_EVENT
        || snapshot->event != HAUNTED_EVENT_MONSTER);
    hide(U.coins, snapshot->phase != HAUNTED_PHASE_EVENT
        || snapshot->event != HAUNTED_EVENT_COINS);
    hide(U.dirt, snapshot->phase != HAUNTED_PHASE_EVENT
        || snapshot->event != HAUNTED_EVENT_DIRT);
    hide(U.modal, snapshot->phase == HAUNTED_PHASE_READY
        || snapshot->phase == HAUNTED_PHASE_EVENT);
    hide(U.prompt, snapshot->phase == HAUNTED_PHASE_TITLE
        || snapshot->phase == HAUNTED_PHASE_SUMMARY);
    lv_anim_delete(U.toast, NULL);
    hide(U.toast, true);

    lv_obj_t *prompt_label = lv_obj_get_user_data(U.prompt);
    if (snapshot->phase == HAUNTED_PHASE_READY) {
        lv_label_set_text(prompt_label, "最下：走一步");
    } else if (snapshot->phase == HAUNTED_PHASE_EVENT) {
        lv_label_set_text(prompt_label,
            snapshot->event == HAUNTED_EVENT_MONSTER ? "最下：跳过去"
            : snapshot->event == HAUNTED_EVENT_DIRT ? "中间：吹散"
            : "最上：吸金币");
    }

    if (snapshot->phase == HAUNTED_PHASE_TITLE) {
        lv_label_set_text(U.modal_title, "路易吉鬼屋");
        lv_label_set_text(U.modal_body,
            "最上：吸\n\n中间：吹\n\n最下：走 / 跳");
        lv_label_set_text(U.modal_footer, "按最下键开始");
    } else if (snapshot->phase == HAUNTED_PHASE_DEAD) {
        lv_obj_set_style_border_color(U.modal, lv_color_hex(C_RED), 0);
        lv_label_set_text(U.modal_title, "被抓住了！");
        lv_label_set_text(U.modal_body, death_body(snapshot));
        lv_label_set_text(U.modal_footer, "最上/中间选择  最下确定");
    } else if (snapshot->phase == HAUNTED_PHASE_SHOP) {
        lv_obj_set_style_border_color(U.modal, lv_color_hex(C_GOLD), 0);
        lv_label_set_text(U.modal_title, "骨头商店");
        lv_label_set_text_fmt(U.modal_body,
            "买 %lu 根骨头\n\n需要 %lu 枚金币\n\n最多可以买 %lu 根",
            (unsigned long)snapshot->shop_quantity,
            (unsigned long)(snapshot->shop_quantity * 2u),
            (unsigned long)snapshot->shop_max_quantity);
        lv_label_set_text(U.modal_footer, "最上 +  中间 -  最下购买\n长按最下返回");
    } else if (snapshot->phase == HAUNTED_PHASE_SUMMARY) {
        lv_obj_set_style_border_color(U.modal, lv_color_hex(C_GREEN), 0);
        lv_label_set_text(U.modal_title, "这一局结束");
        lv_label_set_text_fmt(U.modal_body,
            "得分 %lu\n\n最高分 %lu\n\n金币 %lu   骨头 %lu",
            (unsigned long)snapshot->score,
            (unsigned long)snapshot->persistent.high_score,
            (unsigned long)snapshot->persistent.coins,
            (unsigned long)snapshot->persistent.bones);
        lv_label_set_text(U.modal_footer, "按最下键再玩一局");
    }

    animate_success(feedback_plan);
    U.previous_phase = snapshot->phase;
    U.previous_event = snapshot->event;
}
