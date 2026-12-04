// main/app_home.c —— “慢慢来”的学习页、设置页、计时页、音量页与唤醒/考核入口。
//
// 三键语义（学习页）：上=发音，下=暂停关屏，确定=进入设置（长按也进入设置）。
// 暂停使用 key-only 深睡，唤醒后回到同一个词，不触发考核。
#include "app_home.h"

#include "bsp_battery.h"
#include "bsp_button.h"
#include "bsp_display.h"
#include "pq_fonts.h"
#include "pq_ui.h"
#include "power.h"
#include "slowly_alarm.h"
#include "slowly_audio.h"
#include "slowly_voice.h"
#include "slowly_progress_store.h"
#include "slowly_settings.h"
#include "ui_strings.h"
#include "wordbank_data.h"

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char *TAG = "slowly_home";

static uint16_t s_index;

static int utf8_codepoints(const char *s)
{
    int n = 0;
    for (; *s; s++) {
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    }
    return n;
}

#define POWER_MODE_QUIZ 1
#define POWER_MODE_PAUSE 2
#define MINUTE_COUNT 5
#define ALARM_TIMEOUT_MS 60000
#define VOLUME_MIN 10
#define VOLUME_STEP 10

static const uint16_t MINUTE_STEPS[MINUTE_COUNT] = {1, 5, 10, 15, 20};

typedef enum {
    SCREEN_COVER,
    SCREEN_STUDY,
    SCREEN_SETTINGS,
    SCREEN_TIMER,
    SCREEN_VOLUME,
    SCREEN_WAKE,
    SCREEN_EARLY,
    SCREEN_TEST_READ,
    SCREEN_TEST_MEANING,
    SCREEN_SPELL,
    SCREEN_FEEDBACK,
    SCREEN_COMPLETE,
    SCREEN_VERSION,
} screen_t;

static lv_obj_t *s_page;
static lv_obj_t *s_battery;
static lv_obj_t *s_progress;
static lv_obj_t *s_ipa_row;
static lv_obj_t *s_word;
static lv_obj_t *s_ipa;
static lv_obj_t *s_pos;
static lv_obj_t *s_zh;
static lv_obj_t *s_sense_rows[2];
static lv_obj_t *s_sense_ipa[2];
static lv_obj_t *s_sense_pos[2];
static lv_obj_t *s_sense_zh[2];
static lv_obj_t *s_forms;
static lv_obj_t *s_example;
static lv_obj_t *s_body;
static lv_obj_t *s_hint;
static lv_obj_t *s_settings_rows[2];
static lv_obj_t *s_settings_labels[2];

#define MAX_TILES 16
static char s_tiles[MAX_TILES];
static int s_tile_count;
static int s_cursor;
static char s_placed[16];
static int s_placed_count;
static int s_per_row;
static int s_row0_count;
static int s_row1_count;
static bool s_spell_ok;
static lv_obj_t *s_tile_rows[MAX_TILES];
static lv_obj_t *s_tile_labels[MAX_TILES];
static lv_obj_t *s_slots;
static lv_obj_t *s_verdict;
static lv_obj_t *s_choice;
static lv_obj_t *s_choice_alt;
static uint8_t s_feedback_choice;
static lv_obj_t *s_complete_a;
static lv_obj_t *s_complete_b;
static uint8_t s_complete_choice;

static screen_t s_screen;
static uint8_t s_minute_idx = 2;
static uint8_t s_settings_sel;
static uint64_t s_remaining_us;
static bool s_active;
static bool s_read_revealed;
static bool s_meaning_revealed;
static int64_t s_click_block_until;
static bool s_wait_release;

static void render_sense_rows(const slowly_word_t *w);

static void refresh_battery(void)
{
    if (!s_battery) return;
    const int soc = bsp_battery_soc();
    char text[32];
    if (soc < 0) {
        snprintf(text, sizeof text, "%s --", SLOWLY_TXT_BATTERY);
    } else {
        snprintf(text, sizeof text, "%s %d%%", SLOWLY_TXT_BATTERY, soc);
    }
    lv_label_set_text(s_battery, text);
}

void app_home_refresh_battery(void)
{
    if (!bsp_lvgl_lock(300)) return;
    refresh_battery();
    bsp_lvgl_unlock();
}

static void refresh_progress(void)
{
    if (!s_progress) return;
    const uint16_t total = slowly_word_count;
    const uint16_t seen = slowly_progress_seen_count(slowly_progress_store_get(), total);
    char text[24];
    snprintf(text, sizeof text, "%u / %u", (unsigned)seen, (unsigned)total);
    lv_label_set_text(s_progress, text);
}

static void page_close(void)
{
    pq_ui_page_delete(&s_page);
    s_battery = NULL;
    s_progress = NULL;
    s_ipa_row = NULL;
    s_word = NULL;
    s_ipa = NULL;
    s_pos = NULL;
    s_zh = NULL;
    for (int i = 0; i < 2; i++) {
        s_sense_rows[i] = NULL;
        s_sense_ipa[i] = NULL;
        s_sense_pos[i] = NULL;
        s_sense_zh[i] = NULL;
    }
    s_forms = NULL;
    s_example = NULL;
    s_body = NULL;
    s_hint = NULL;
    s_settings_rows[0] = s_settings_rows[1] = NULL;
    s_settings_labels[0] = s_settings_labels[1] = NULL;
    s_slots = NULL;
    s_verdict = NULL;
    s_choice = NULL;
    s_choice_alt = NULL;
    s_complete_a = NULL;
    s_complete_b = NULL;
    for (int i = 0; i < MAX_TILES; i++) {
        s_tile_rows[i] = NULL;
        s_tile_labels[i] = NULL;
    }
}

static void page_open(const char *title)
{
    page_close();
    s_page = pq_ui_page_create(title);

    s_battery = pq_ui_text(s_page, "", 0, 0, &pq_font_16, PQ_COLOR_MUTED);
    lv_obj_set_width(s_battery, 100);
    lv_obj_set_style_text_align(s_battery, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_align(s_battery, LV_ALIGN_TOP_RIGHT, -12, 12);
    refresh_battery();
}

static void add_hint_small(const char *text)
{
    s_hint = pq_ui_text(s_page, text, 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_hint, LV_PCT(92));
    lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_hint, LV_ALIGN_BOTTOM_MID, 0, -10);
}

// 一枚“按键”徽标 + 右侧动作说明，构成图形化的按键指示。
static void legend_row(int y, int badge_w, const char *key, const char *action)
{
    lv_obj_t *badge = pq_ui_row(s_page, 16, y, badge_w, 26, true);
    lv_obj_t *label = lv_label_create(badge);
    lv_obj_set_style_text_font(label, &pq_font_16, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(PQ_COLOR_INK), 0);
    lv_label_set_text(label, key);
    lv_obj_center(label);

    pq_ui_text(s_page, action, 16 + badge_w + 12, y + 4, &pq_font_14, PQ_COLOR_MUTED);
}

static void render_study(void)
{
    if (!s_page || slowly_word_count == 0) return;
    if (s_index >= slowly_word_count) s_index = 0;
    const slowly_word_t *w = &slowly_words[s_index];

    char ipa[64];
    snprintf(ipa, sizeof ipa, "/%s/", w->ipa);

    lv_obj_set_style_text_font(s_word, &pq_font_word_32, 0);
    lv_label_set_text(s_word, w->word);
    lv_label_set_text(s_ipa, ipa);
    lv_label_set_text(s_pos, w->pos);
    lv_obj_set_style_text_font(
        s_zh, utf8_codepoints(w->zh) > 10 ? &pq_font_16 : &pq_font_20, 0);
    lv_label_set_text(s_zh, w->zh);
    lv_label_set_text(s_example, w->example);
    render_sense_rows(w);

    if (w->past[0] != '\0' && w->pp[0] != '\0') {
        char forms[96];
        snprintf(forms, sizeof forms, "%s %s\n%s %s",
                 SLOWLY_TXT_PAST, w->past, SLOWLY_TXT_PP, w->pp);
        lv_label_set_text(s_forms, forms);
        lv_obj_clear_flag(s_forms, LV_OBJ_FLAG_HIDDEN);
        lv_obj_align(s_example, LV_ALIGN_TOP_MID, 0, 212);
    } else {
        lv_obj_add_flag(s_forms, LV_OBJ_FLAG_HIDDEN);
        lv_obj_align(s_example, LV_ALIGN_TOP_MID, 0, 172);
    }
}

static void create_ipa_row(int y)
{
    s_ipa_row = lv_obj_create(s_page);
    lv_obj_set_size(s_ipa_row, 216, 30);
    lv_obj_align(s_ipa_row, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_set_style_bg_opa(s_ipa_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_ipa_row, 0, 0);
    lv_obj_set_style_pad_all(s_ipa_row, 0, 0);
    lv_obj_set_style_pad_column(s_ipa_row, 14, 0);
    lv_obj_set_flex_flow(s_ipa_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_ipa_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(s_ipa_row, LV_OBJ_FLAG_SCROLLABLE);

    s_ipa = pq_ui_text(s_ipa_row, "", 0, 0, &pq_font_ipa_20, PQ_COLOR_ACCENT);
    s_pos = pq_ui_text(s_ipa_row, "", 0, 0, &pq_font_14, PQ_COLOR_MUTED);
}

// 双读音词的两行“音标 + 词性 + 中文”。单读音词不用这两行，布局与 v1 相同。
static void create_sense_rows(int y)
{
    for (int i = 0; i < 2; i++) {
        lv_obj_t *row = lv_obj_create(s_page);
        s_sense_rows[i] = row;
        lv_obj_set_size(row, 216, 28);
        lv_obj_align(row, LV_ALIGN_TOP_MID, 0, y + i * 28);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(row, 0, 0);
        lv_obj_set_style_pad_all(row, 0, 0);
        lv_obj_set_style_pad_column(row, 8, 0);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                              LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        s_sense_ipa[i] = pq_ui_text(row, "", 0, 0, &pq_font_ipa_20, PQ_COLOR_ACCENT);
        s_sense_pos[i] = pq_ui_text(row, "", 0, 0, &pq_font_14, PQ_COLOR_MUTED);
        s_sense_zh[i] = pq_ui_text(row, "", 0, 0, &pq_font_16, PQ_COLOR_INK);
        lv_obj_add_flag(row, LV_OBJ_FLAG_HIDDEN);
    }
}

static void render_sense_rows(const slowly_word_t *w)
{
    const bool dual = w->ipa2[0] != '\0';

    if (s_ipa_row) {
        if (dual) lv_obj_add_flag(s_ipa_row, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_clear_flag(s_ipa_row, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_zh) {
        if (dual) lv_obj_add_flag(s_zh, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_clear_flag(s_zh, LV_OBJ_FLAG_HIDDEN);
    }

    for (int i = 0; i < 2; i++) {
        if (!s_sense_rows[i]) continue;
        if (!dual) {
            lv_obj_add_flag(s_sense_rows[i], LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        lv_obj_clear_flag(s_sense_rows[i], LV_OBJ_FLAG_HIDDEN);
        const char *ipa = i == 0 ? w->ipa : w->ipa2;
        const char *pos = i == 0 ? w->pos : w->pos2;
        const char *zh = i == 0 ? w->zh : w->zh2;
        char buf[48];
        snprintf(buf, sizeof buf, "/%s/", ipa);
        lv_label_set_text(s_sense_ipa[i], buf);
        lv_label_set_text(s_sense_pos[i], pos);
        lv_label_set_text(s_sense_zh[i], zh);
    }
}

static void show_cover(void)
{
    s_screen = SCREEN_COVER;
    page_open("");
    if (s_battery) lv_obj_add_flag(s_battery, LV_OBJ_FLAG_HIDDEN);

    lv_obj_set_style_bg_grad_color(s_page, lv_color_hex(0x121C26), 0);
    lv_obj_set_style_bg_grad_dir(s_page, LV_GRAD_DIR_VER, 0);

    lv_obj_t *mark = pq_ui_text(s_page, "SLOWLY", 0, 0, &pq_font_latin_16, PQ_COLOR_MUTED);
    lv_obj_set_width(mark, 216);
    lv_obj_set_style_text_letter_space(mark, 6, 0);
    lv_obj_set_style_text_align(mark, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(mark, LV_ALIGN_TOP_MID, 0, 28);

    lv_obj_t *outer = lv_obj_create(s_page);
    lv_obj_set_size(outer, 128, 128);
    lv_obj_align(outer, LV_ALIGN_TOP_MID, 0, 64);
    lv_obj_set_style_radius(outer, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(outer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(outer, 1, 0);
    lv_obj_set_style_border_color(outer, lv_color_hex(PQ_COLOR_ACCENT), 0);
    lv_obj_set_style_border_opa(outer, LV_OPA_20, 0);
    lv_obj_set_style_pad_all(outer, 0, 0);
    lv_obj_clear_flag(outer, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *ring = lv_obj_create(s_page);
    lv_obj_set_size(ring, 108, 108);
    lv_obj_align(ring, LV_ALIGN_TOP_MID, 0, 74);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ring, 2, 0);
    lv_obj_set_style_border_color(ring, lv_color_hex(PQ_COLOR_ACCENT), 0);
    lv_obj_set_style_border_opa(ring, LV_OPA_50, 0);
    lv_obj_set_style_pad_all(ring, 0, 0);
    lv_obj_clear_flag(ring, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *slow = pq_ui_text(s_page, "慢", 0, 0, &pq_font_20, PQ_COLOR_ACCENT);
    lv_obj_set_width(slow, 108);
    lv_obj_set_style_text_align(slow, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(slow, LV_ALIGN_TOP_MID, 0, 113);

    lv_obj_t *title = pq_ui_text(s_page, SLOWLY_TXT_TITLE_FULL, 0, 0, &pq_font_20,
                                 PQ_COLOR_INK);
    lv_obj_set_width(title, 216);
    lv_obj_set_style_text_letter_space(title, 0, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 196);

    lv_obj_t *edition = pq_ui_text(s_page, SLOWLY_TXT_EDITION, 0, 0, &pq_font_14,
                                   PQ_COLOR_INK);
    lv_obj_set_width(edition, 216);
    lv_obj_set_style_text_letter_space(edition, 2, 0);
    lv_obj_set_style_text_align(edition, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(edition, LV_ALIGN_TOP_MID, 0, 232);

    lv_obj_t *tagline = pq_ui_text(s_page, SLOWLY_TXT_COVER_TAGLINE, 0, 0, &pq_font_14,
                                   PQ_COLOR_MUTED);
    lv_obj_set_width(tagline, 216);
    lv_obj_set_style_text_align(tagline, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(tagline, LV_ALIGN_TOP_MID, 0, 258);

    add_hint_small(SLOWLY_TXT_START_HINT);
    ESP_LOGI(TAG, "开机封面");
}

static void show_study(void)
{
    s_screen = SCREEN_STUDY;
    page_open(SLOWLY_TXT_TITLE);

    s_progress = pq_ui_text(s_page, "", 84, 12, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_progress, 60);
    lv_obj_set_style_text_align(s_progress, LV_TEXT_ALIGN_CENTER, 0);
    refresh_progress();

    s_word = pq_ui_text(s_page, "", 0, 0, &pq_font_word_32, PQ_COLOR_INK);
    lv_obj_set_width(s_word, 216);
    lv_obj_set_style_text_align(s_word, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_word, LV_ALIGN_TOP_MID, 0, 40);

    create_ipa_row(88);
    create_sense_rows(88);

    s_zh = pq_ui_text(s_page, "", 0, 0, &pq_font_20, PQ_COLOR_INK);
    lv_obj_set_width(s_zh, 216);
    lv_obj_set_style_text_align(s_zh, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_zh, LV_LABEL_LONG_WRAP);
    lv_obj_align(s_zh, LV_ALIGN_TOP_MID, 0, 126);

    s_forms = pq_ui_text(s_page, "", 0, 0, &pq_font_16, PQ_COLOR_MUTED);
    lv_obj_set_width(s_forms, 216);
    lv_obj_set_style_text_align(s_forms, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_forms, LV_ALIGN_TOP_MID, 0, 160);

    s_example = pq_ui_text(s_page, "", 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_example, 216);
    lv_obj_set_style_text_align(s_example, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_example, LV_LABEL_LONG_WRAP);
    lv_obj_align(s_example, LV_ALIGN_TOP_MID, 0, 212);

    add_hint_small(SLOWLY_TXT_STUDY_HINT);
    render_study();
}

static void render_settings(void)
{
    for (int i = 0; i < 2; i++) {
        if (!s_settings_rows[i]) continue;
        const bool selected = i == s_settings_sel;
        lv_obj_set_style_border_color(
            s_settings_rows[i], lv_color_hex(selected ? PQ_COLOR_ACCENT : PQ_COLOR_BG), 0);
        lv_obj_set_style_bg_color(
            s_settings_rows[i], lv_color_hex(selected ? PQ_COLOR_PANEL : PQ_COLOR_BG), 0);
        lv_obj_set_style_text_color(s_settings_labels[i],
                                    lv_color_hex(selected ? PQ_COLOR_INK : PQ_COLOR_MUTED), 0);
    }
}

static void show_settings(void)
{
    s_screen = SCREEN_SETTINGS;
    page_open(SLOWLY_TXT_SETTINGS);

    const char *items[2] = {SLOWLY_TXT_TIMER_ITEM, SLOWLY_TXT_VOLUME};
    for (int i = 0; i < 2; i++) {
        const bool selected = i == s_settings_sel;
        s_settings_rows[i] = pq_ui_row(s_page, 12, 80 + i * 50, 216, 36, selected);
        s_settings_labels[i] = lv_label_create(s_settings_rows[i]);
        lv_obj_set_style_text_font(s_settings_labels[i], &pq_font_20, 0);
        lv_obj_set_style_text_color(
            s_settings_labels[i], lv_color_hex(selected ? PQ_COLOR_INK : PQ_COLOR_MUTED), 0);
        lv_label_set_text(s_settings_labels[i], items[i]);
        lv_obj_align(s_settings_labels[i], LV_ALIGN_LEFT_MID, 12, 0);
    }

    add_hint_small(SLOWLY_TXT_SETTINGS_HINT);
    render_settings();
}

static void render_timer(void)
{
    if (!s_body) return;
    char text[32];
    snprintf(text, sizeof text, "%u %s", (unsigned)MINUTE_STEPS[s_minute_idx],
             SLOWLY_TXT_MINUTES);
    lv_label_set_text(s_body, text);
}

static void show_timer(void)
{
    s_screen = SCREEN_TIMER;
    page_open(SLOWLY_TXT_SET_TIMER);

    s_body = pq_ui_text(s_page, "", 0, 0, &pq_font_20, PQ_COLOR_ACCENT);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 64);

    legend_row(152, 64, SLOWLY_TXT_KEY_UP, SLOWLY_TXT_TIME_PLUS);
    legend_row(196, 64, SLOWLY_TXT_KEY_DOWN, SLOWLY_TXT_TIME_MINUS);
    legend_row(240, 64, SLOWLY_TXT_KEY_OK, SLOWLY_TXT_BACK);

    render_timer();
}

static void render_volume(void)
{
    if (!s_body) return;
    char text[16];
    snprintf(text, sizeof text, "%u%%", (unsigned)slowly_settings_volume());
    lv_label_set_text(s_body, text);
}

static void show_volume(void)
{
    s_screen = SCREEN_VOLUME;
    page_open(SLOWLY_TXT_VOLUME);

    s_body = pq_ui_text(s_page, "", 0, 0, &pq_font_word_32, PQ_COLOR_ACCENT);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 64);

    legend_row(146, 64, SLOWLY_TXT_KEY_UP, SLOWLY_TXT_LOUDER);
    legend_row(188, 64, SLOWLY_TXT_KEY_DOWN, SLOWLY_TXT_QUIETER);
    legend_row(230, 64, SLOWLY_TXT_KEY_OK, SLOWLY_TXT_TRY);
    legend_row(272, 96, SLOWLY_TXT_KEY_LONG_OK, SLOWLY_TXT_BACK);

    render_volume();
}

static void on_alarm_timeout(void)
{
    const esp_err_t err = pq_power_sleep_key_only(POWER_MODE_QUIZ, s_index);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "自动停铃后入睡失败: %s", esp_err_to_name(err));
    }
}

static void show_wake(void)
{
    s_screen = SCREEN_WAKE;
    page_open(SLOWLY_TXT_TIME_UP);

    s_body = pq_ui_text(s_page, SLOWLY_TXT_WAKE_HINT, 0, 0, &pq_font_20, PQ_COLOR_INK);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_body, LV_ALIGN_CENTER, 0, 0);

    slowly_alarm_start(ALARM_TIMEOUT_MS, on_alarm_timeout);
}

static void show_early(void)
{
    s_screen = SCREEN_EARLY;
    page_open(SLOWLY_TXT_NOT_YET);

    const unsigned minutes = (unsigned)(s_remaining_us / (60ULL * 1000ULL * 1000ULL));
    const unsigned seconds = (unsigned)((s_remaining_us / 1000000ULL) % 60ULL);
    char text[16];
    snprintf(text, sizeof text, "%02u:%02u", minutes, seconds);

    s_body = pq_ui_text(s_page, text, 0, 0, &pq_font_word_32, PQ_COLOR_ACCENT);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 64);

    legend_row(160, 64, SLOWLY_TXT_KEY_UP, SLOWLY_TXT_KEEP_WAITING);
    legend_row(198, 64, SLOWLY_TXT_KEY_DOWN, SLOWLY_TXT_TEST_NOW);
    legend_row(236, 64, SLOWLY_TXT_KEY_OK, SLOWLY_TXT_CANCEL_TIMER);

    add_hint_small("");
}

static void show_test_read(void)
{
    s_screen = SCREEN_TEST_READ;
    s_read_revealed = false;
    page_open(SLOWLY_TXT_READ_WORD);

    s_body = pq_ui_text(s_page, SLOWLY_TXT_TEST_READ_PROMPT, 0, 0, &pq_font_20, PQ_COLOR_INK);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_body, LV_LABEL_LONG_WRAP);
    lv_obj_align(s_body, LV_ALIGN_CENTER, 0, 0);

    add_hint_small(SLOWLY_TXT_TEST_READ_HINT);
}

static void show_test_meaning(void)
{
    s_screen = SCREEN_TEST_MEANING;
    s_meaning_revealed = false;
    page_open(SLOWLY_TXT_SAY_MEANING);

    s_body = pq_ui_text(s_page, SLOWLY_TXT_SAY_PROMPT, 0, 0, &pq_font_20, PQ_COLOR_INK);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_body, LV_LABEL_LONG_WRAP);
    lv_obj_align(s_body, LV_ALIGN_CENTER, 0, 0);

    add_hint_small(SLOWLY_TXT_SAY_HINT);
}

// 中文揭示：单读音词只显示中文；双读音词按词性分行显示对应中文。
static void render_meaning_reveal(void)
{
    const slowly_word_t *w = &slowly_words[s_index];
    char buf[96];
    if (w->ipa2[0] != '\0') {
        snprintf(buf, sizeof buf, "%s %s\n%s %s", w->pos, w->zh, w->pos2, w->zh2);
        lv_obj_set_style_text_font(s_body, &pq_font_16, 0);
    } else {
        snprintf(buf, sizeof buf, "%s", w->zh);
        lv_obj_set_style_text_font(s_body, &pq_font_20, 0);
    }
    lv_label_set_text(s_body, buf);
}

static void build_tiles(const char *word)
{
    bool used[26] = {0};
    s_tile_count = 0;
    s_cursor = 0;
    for (size_t i = 0; word[i]; i++) {
        const int c = word[i] - 'a';
        if (c < 0 || c >= 26 || used[c]) continue;
        used[c] = true;
        s_tiles[s_tile_count++] = word[i];
    }

    int want = s_tile_count < 8 ? 3 : 2;
    if (s_tile_count + want > MAX_TILES) want = MAX_TILES - s_tile_count;
    while (want > 0) {
        const char c = (char)('a' + esp_random() % 26);
        if (used[c - 'a']) continue;
        used[c - 'a'] = true;
        s_tiles[s_tile_count++] = c;
        want--;
    }

    // 先按字母序整理，再打乱位置，避免靠固定槽位记忆。
    for (int i = 1; i < s_tile_count; i++) {
        const char key = s_tiles[i];
        int j = i - 1;
        while (j >= 0 && s_tiles[j] > key) {
            s_tiles[j + 1] = s_tiles[j];
            j--;
        }
        s_tiles[j + 1] = key;
    }
    for (int i = s_tile_count - 1; i > 0; i--) {
        const int j = (int)(esp_random() % (uint32_t)(i + 1));
        const char tmp = s_tiles[i];
        s_tiles[i] = s_tiles[j];
        s_tiles[j] = tmp;
    }
}

static void render_slots(void)
{
    if (!s_slots) return;
    const char *word = slowly_words[s_index].word;
    const size_t len = strlen(word);
    lv_obj_set_style_text_font(s_slots, &pq_font_word_32, 0);
    lv_obj_set_style_text_letter_space(s_slots, len > 8 ? -2 : 0, 0);
    char text[64];
    size_t p = 0;
    for (size_t i = 0; i < len && p + 2 < sizeof text; i++) {
        if (i) text[p++] = ' ';
        text[p++] = (size_t)s_placed_count > i ? s_placed[i] : '_';
    }
    text[p] = '\0';
    lv_label_set_text(s_slots, text);
}

static void render_spell_cursor(void)
{
    for (int i = 0; i < s_tile_count; i++) {
        if (!s_tile_rows[i]) continue;
        const bool selected = i == s_cursor;
        lv_obj_set_style_border_color(
            s_tile_rows[i], lv_color_hex(selected ? PQ_COLOR_ACCENT : PQ_COLOR_BG), 0);
        lv_obj_set_style_bg_color(
            s_tile_rows[i], lv_color_hex(selected ? PQ_COLOR_PANEL : PQ_COLOR_BG), 0);
        lv_obj_set_style_text_color(
            s_tile_labels[i], lv_color_hex(selected ? PQ_COLOR_INK : PQ_COLOR_MUTED), 0);
    }
}

static void show_feedback(void);

static void submit_spell(void)
{
    const char *word = slowly_words[s_index].word;
    const size_t len = strlen(word);
    s_spell_ok = (size_t)s_placed_count == len &&
                 memcmp(s_placed, word, len) == 0;
    show_feedback();
}

static void show_spell(void)
{
    s_screen = SCREEN_SPELL;
    page_open(SLOWLY_TXT_SPELL_WORD);

    const char *word = slowly_words[s_index].word;
    build_tiles(word);
    s_placed_count = 0;

    s_slots = pq_ui_text(s_page, "", 0, 0, &pq_font_word_32, PQ_COLOR_INK);
    lv_obj_set_width(s_slots, 216);
    lv_obj_set_style_text_align(s_slots, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_slots, LV_ALIGN_TOP_MID, 0, 40);
    render_slots();

    // 统一两行：7 个 -> 4+3，8 个 -> 4+4，9 个 -> 5+4，10 个 -> 5+5。
    s_row0_count = (s_tile_count + 1) / 2;
    s_per_row = s_row0_count;
    s_row1_count = s_tile_count - s_row0_count;
    int cell_w = 216 / s_per_row;
    if (cell_w > 38) cell_w = 38;
    if (cell_w < 26) cell_w = 26;
    const int gap = s_per_row >= 8 ? 4 : 6;

    for (int i = 0; i < s_tile_count; i++) {
        const int row = i < s_row0_count ? 0 : 1;
        const int col = i - (row ? s_row0_count : 0);
        const int row_len = row ? s_row1_count : s_row0_count;
        const int row_x0 = 12 + (216 - row_len * cell_w) / 2;
        const int y = s_row1_count > 0 ? 96 + row * 42 : 110;
        s_tile_rows[i] = pq_ui_row(s_page, row_x0 + col * cell_w, y, cell_w - gap, 36, false);
        s_tile_labels[i] = lv_label_create(s_tile_rows[i]);
        lv_obj_set_style_text_font(s_tile_labels[i], &pq_font_20, 0);
        lv_obj_set_style_text_color(s_tile_labels[i], lv_color_hex(PQ_COLOR_MUTED), 0);
        char letter[2] = {s_tiles[i], '\0'};
        lv_label_set_text(s_tile_labels[i], letter);
        lv_obj_center(s_tile_labels[i]);
    }

    const char *nav = s_row1_count > 0 ? SLOWLY_TXT_SPELL_NAV2 : SLOWLY_TXT_SPELL_NAV1;
    s_hint = pq_ui_text(s_page, nav, 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_hint, 216);
    lv_label_set_long_mode(s_hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(s_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_hint, LV_ALIGN_TOP_MID, 0, s_row1_count > 0 ? 186 : 160);

    render_spell_cursor();
}

static void render_feedback(void)
{
    if (!s_choice || !s_choice_alt) return;
    char buf[32];
    snprintf(buf, sizeof buf, "> %s", SLOWLY_TXT_CONTINUE);
    lv_label_set_text(s_choice, s_feedback_choice == 0 ? buf : SLOWLY_TXT_CONTINUE);
    snprintf(buf, sizeof buf, "> %s", SLOWLY_TXT_SLOWER);
    lv_label_set_text(s_choice_alt, s_feedback_choice == 1 ? buf : SLOWLY_TXT_SLOWER);
    lv_obj_set_style_text_color(
        s_choice, lv_color_hex(s_feedback_choice == 0 ? PQ_COLOR_ACCENT : PQ_COLOR_MUTED), 0);
    lv_obj_set_style_text_color(
        s_choice_alt, lv_color_hex(s_feedback_choice == 1 ? PQ_COLOR_ACCENT : PQ_COLOR_MUTED), 0);
}

static void show_feedback(void)
{
    s_screen = SCREEN_FEEDBACK;
    page_open(SLOWLY_TXT_ANSWER);

    const slowly_word_t *w = &slowly_words[s_index];
    char ipa[64];
    snprintf(ipa, sizeof ipa, "/%s/", w->ipa);

    s_verdict = pq_ui_text(s_page,
                           s_spell_ok ? SLOWLY_TXT_SPELL_OK : SLOWLY_TXT_SPELL_BAD,
                           0, 0, &pq_font_14,
                           s_spell_ok ? PQ_COLOR_OK : PQ_COLOR_WARN);
    lv_obj_set_width(s_verdict, 216);
    lv_obj_set_style_text_align(s_verdict, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_verdict, LV_ALIGN_TOP_MID, 0, 40);

    s_word = pq_ui_text(s_page, w->word, 0, 0, &pq_font_word_32, PQ_COLOR_INK);
    lv_obj_set_width(s_word, 216);
    lv_obj_set_style_text_align(s_word, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_word, LV_ALIGN_TOP_MID, 0, 64);

    create_ipa_row(110);
    create_sense_rows(110);
    lv_label_set_text(s_ipa, ipa);
    lv_label_set_text(s_pos, w->pos);

    s_zh = pq_ui_text(s_page, w->zh, 0, 0, &pq_font_20, PQ_COLOR_INK);
    lv_obj_set_style_text_font(
        s_zh, utf8_codepoints(w->zh) > 10 ? &pq_font_16 : &pq_font_20, 0);
    lv_obj_set_width(s_zh, 216);
    lv_obj_set_style_text_align(s_zh, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_zh, LV_ALIGN_TOP_MID, 0, 140);
    render_sense_rows(w);

    s_forms = pq_ui_text(s_page, "", 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_forms, 216);
    lv_obj_set_style_text_align(s_forms, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_forms, LV_ALIGN_TOP_MID, 0, 172);

    s_example = pq_ui_text(s_page, w->example, 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_example, 216);
    lv_obj_set_style_text_align(s_example, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_example, LV_LABEL_LONG_WRAP);

    if (w->past[0] != '\0' && w->pp[0] != '\0') {
        char forms[96];
        snprintf(forms, sizeof forms, "%s %s\n%s %s",
                 SLOWLY_TXT_PAST, w->past, SLOWLY_TXT_PP, w->pp);
        lv_label_set_text(s_forms, forms);
        lv_obj_align(s_example, LV_ALIGN_TOP_MID, 0, 218);
    } else {
        lv_obj_add_flag(s_forms, LV_OBJ_FLAG_HIDDEN);
        lv_obj_align(s_example, LV_ALIGN_TOP_MID, 0, 172);
    }

    s_feedback_choice = s_spell_ok ? 0 : 1;
    s_choice = pq_ui_text(s_page, SLOWLY_TXT_CONTINUE, 16, 288, &pq_font_14, PQ_COLOR_ACCENT);
    lv_obj_set_width(s_choice, 100);
    lv_obj_set_style_text_align(s_choice, LV_TEXT_ALIGN_CENTER, 0);
    s_choice_alt = pq_ui_text(s_page, SLOWLY_TXT_SLOWER, 128, 288, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_choice_alt, 96);
    lv_obj_set_style_text_align(s_choice_alt, LV_TEXT_ALIGN_CENTER, 0);
    render_feedback();
}

static void render_complete(void)
{
    if (!s_complete_a || !s_complete_b) return;
    char buf[64];
    snprintf(buf, sizeof buf, "> %s", SLOWLY_TXT_AGAIN);
    lv_label_set_text(s_complete_a, s_complete_choice == 0 ? buf : SLOWLY_TXT_AGAIN);
    snprintf(buf, sizeof buf, "> %s", SLOWLY_TXT_NEXT_VERSION);
    lv_label_set_text(s_complete_b, s_complete_choice == 1 ? buf : SLOWLY_TXT_NEXT_VERSION);
    lv_obj_set_style_text_color(
        s_complete_a, lv_color_hex(s_complete_choice == 0 ? PQ_COLOR_ACCENT : PQ_COLOR_MUTED), 0);
    lv_obj_set_style_text_color(
        s_complete_b, lv_color_hex(s_complete_choice == 1 ? PQ_COLOR_ACCENT : PQ_COLOR_MUTED), 0);
}

static void show_complete(void)
{
    s_screen = SCREEN_COMPLETE;
    page_open(SLOWLY_TXT_FINISHED);

    const uint16_t total = slowly_word_count;
    const uint16_t seen = slowly_progress_seen_count(slowly_progress_store_get(), total);
    char text[24];
    snprintf(text, sizeof text, "%u / %u", (unsigned)seen, (unsigned)total);

    s_body = pq_ui_text(s_page, text, 0, 0, &pq_font_word_32, PQ_COLOR_ACCENT);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_body, LV_ALIGN_TOP_MID, 0, 64);

    char edition[48];
    snprintf(edition, sizeof edition, "%s · %s", SLOWLY_TXT_EDITION, SLOWLY_VERSION);
    lv_obj_t *version = pq_ui_text(s_page, edition, 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(version, 216);
    lv_obj_set_style_text_align(version, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(version, LV_ALIGN_TOP_MID, 0, 112);

    s_complete_choice = 0;
    s_complete_a = pq_ui_text(s_page, "", 0, 0, &pq_font_14, PQ_COLOR_ACCENT);
    lv_obj_set_width(s_complete_a, 216);
    lv_obj_set_style_text_align(s_complete_a, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_complete_a, LV_ALIGN_TOP_MID, 0, 210);

    s_complete_b = pq_ui_text(s_page, "", 0, 0, &pq_font_14, PQ_COLOR_MUTED);
    lv_obj_set_width(s_complete_b, 216);
    lv_obj_set_style_text_align(s_complete_b, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_complete_b, LV_ALIGN_TOP_MID, 0, 246);

    add_hint_small(SLOWLY_TXT_COMPLETE_HINT);
    render_complete();
    ESP_LOGI(TAG, "完成页: %u/%u 版本 %s", (unsigned)seen, (unsigned)total, SLOWLY_VERSION);
}

static void show_version(void)
{
    s_screen = SCREEN_VERSION;
    page_open(SLOWLY_TXT_NEXT_VERSION);

    s_body = pq_ui_text(s_page, SLOWLY_TXT_FLASH_HINT, 0, 0, &pq_font_20, PQ_COLOR_INK);
    lv_obj_set_width(s_body, 216);
    lv_obj_set_style_text_align(s_body, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_body, LV_LABEL_LONG_WRAP);
    lv_obj_align(s_body, LV_ALIGN_CENTER, 0, 0);

    add_hint_small(SLOWLY_TXT_ANY_KEY);
}

static void advance_to_next_word(void)
{
    const uint16_t total = slowly_word_count;
    slowly_progress_t *p = slowly_progress_store_get();
    if (total == 0 || slowly_progress_complete(p, total)) {
        show_complete();
        return;
    }
    const uint16_t next = slowly_progress_pick_unseen(p, total, esp_random());
    if (next == UINT16_MAX) {
        show_complete();
        return;
    }
    s_index = next;
    show_study();
}

static void show_error_hint(esp_err_t err)
{
    if (!bsp_lvgl_lock(500)) return;
    if (s_hint) {
        lv_label_set_text(s_hint,
                          err == ESP_ERR_INVALID_STATE ? SLOWLY_TXT_RELEASE_KEY
                                                       : SLOWLY_TXT_SLEEP_FAILED);
    }
    bsp_lvgl_unlock();
}

static void enter_sleep(void)
{
    const uint64_t us = (uint64_t)MINUTE_STEPS[s_minute_idx] * 60ULL * 1000ULL * 1000ULL;
    const esp_err_t err = pq_power_sleep(us, POWER_MODE_QUIZ, s_index);
    if (err != ESP_OK) show_error_hint(err);
}

static void enter_pause(void)
{
    const esp_err_t err = pq_power_sleep_key_only(POWER_MODE_PAUSE, s_index);
    if (err != ESP_OK) show_error_hint(err);
}

static void enter_resleep(void)
{
    if (s_remaining_us < 1000000ULL) {
        if (bsp_lvgl_lock(500)) {
            show_test_read();
            bsp_lvgl_unlock();
        }
        return;
    }
    const esp_err_t err = pq_power_sleep(s_remaining_us, POWER_MODE_QUIZ, s_index);
    if (err != ESP_OK) show_error_hint(err);
}

void app_home_open(void)
{
    s_active = true;
    s_minute_idx = slowly_settings_minutes_index();


    const pq_power_info_t *info = pq_power_info();
    const bool known_word = info->restored && info->arg < slowly_word_count;
    const bool quiz_word = known_word && info->mode == POWER_MODE_QUIZ;
    const bool paused = known_word && info->mode == POWER_MODE_PAUSE;
    if (known_word) s_index = (uint16_t)info->arg;

    if (quiz_word && info->wake == PQ_WAKE_TIMER) {
        show_wake();
        ESP_LOGI(TAG, "定时唤醒: 第 %u 个词", (unsigned)s_index);
    } else if (quiz_word && info->wake == PQ_WAKE_KEY) {
        const uint64_t requested = info->last.requested_us;
        const uint64_t measured = info->last.measured_us;
        const uint64_t remaining = requested > measured ? requested - measured : 0;
        if (remaining >= 1000000ULL) {
            s_remaining_us = remaining;
            show_early();
            ESP_LOGI(TAG, "提前唤醒: 还剩 %llu us", (unsigned long long)remaining);
        } else {
            show_test_read();
        }
    } else if (known_word) {
        show_study();
        if (paused) ESP_LOGI(TAG, "暂停后恢复: 第 %u 个词", (unsigned)s_index);
    } else {
        show_cover();
    }
}

bool app_home_is_active(void)
{
    return s_active;
}

void app_home_handle_key(bsp_btn_t btn, bsp_btn_ev_t ev)
{
    if (!s_active || slowly_word_count == 0) return;
    if (ev == BSP_BTN_RELEASE) {
        s_wait_release = false;
        return;
    }
    if (ev != BSP_BTN_CLICK && ev != BSP_BTN_LONG) return;
    if (!bsp_lvgl_lock(300)) return;

    if (ev == BSP_BTN_CLICK &&
        (s_wait_release || esp_timer_get_time() < s_click_block_until)) {
        bsp_lvgl_unlock();
        return;
    }

    bool go_settings = false;
    bool go_timer = false;
    bool go_volume = false;
    bool go_study = false;
    bool go_test_read = false;
    bool go_sleep = false;
    bool go_pause = false;
    bool go_resleep = false;
    bool stop_alarm = false;
    bool play_read = false;

    if (s_screen == SCREEN_COVER) {
        advance_to_next_word();
    } else if (s_screen == SCREEN_STUDY) {
        if (ev == BSP_BTN_CLICK) {
            if (btn == BSP_BTN_UP) {
                slowly_audio_play(s_index);
            } else if (btn == BSP_BTN_DOWN) {
                go_sleep = true;  // 下：直接用上次的分钟数进入番茄深睡
            } else {
                go_pause = true;  // 确定：暂停学习，关屏后按键回本页
            }
        } else if (btn == BSP_BTN_OK) {
            go_settings = true;
        }
    } else if (s_screen == SCREEN_SETTINGS) {
        if (ev == BSP_BTN_CLICK) {
            if (btn == BSP_BTN_UP) {
                s_settings_sel = 0;
                render_settings();
            } else if (btn == BSP_BTN_DOWN) {
                s_settings_sel = 1;
                render_settings();
            } else if (s_settings_sel == 0) {
                go_timer = true;
            } else {
                go_volume = true;
            }
        } else if (btn == BSP_BTN_OK) {
            go_study = true;
        }
    } else if (s_screen == SCREEN_TIMER) {
        if (ev == BSP_BTN_CLICK) {
            if (btn == BSP_BTN_UP && s_minute_idx + 1 < MINUTE_COUNT) {
                s_minute_idx++;
                slowly_settings_set_minutes_index(s_minute_idx);
                render_timer();
            } else if (btn == BSP_BTN_DOWN && s_minute_idx > 0) {
                s_minute_idx--;
                slowly_settings_set_minutes_index(s_minute_idx);
                render_timer();
            } else if (btn == BSP_BTN_OK) {
                go_settings = true;
            }
        } else if (btn == BSP_BTN_OK) {
            go_settings = true;  // 返回设置页；调整已实时保存
        }
    } else if (s_screen == SCREEN_VOLUME) {
        if (ev == BSP_BTN_CLICK) {
            uint8_t volume = slowly_settings_volume();
            if (btn == BSP_BTN_UP) {
                volume = volume + VOLUME_STEP > 100 ? 100 : (uint8_t)(volume + VOLUME_STEP);
                if (volume < VOLUME_MIN) volume = VOLUME_MIN;
                slowly_settings_set_volume(volume);
                slowly_audio_set_volume(volume);
                render_volume();
            } else if (btn == BSP_BTN_DOWN) {
                volume = volume < VOLUME_MIN + VOLUME_STEP ? VOLUME_MIN
                                                           : (uint8_t)(volume - VOLUME_STEP);
                slowly_settings_set_volume(volume);
                slowly_audio_set_volume(volume);
                render_volume();
            } else {
                slowly_audio_play(s_index);
            }
        } else if (btn == BSP_BTN_OK) {
            go_settings = true;
        }
    } else if (s_screen == SCREEN_EARLY) {
        if (ev == BSP_BTN_CLICK) {
            if (btn == BSP_BTN_UP) {
                go_resleep = true;
            } else if (btn == BSP_BTN_DOWN) {
                go_test_read = true;
            } else {
                go_study = true;  // 取消计时，回到学习页
            }
        } else if (btn == BSP_BTN_OK) {
            go_study = true;
        }
    } else if (s_screen == SCREEN_WAKE) {
        stop_alarm = true;
        go_test_read = true;
    } else if (s_screen == SCREEN_TEST_READ) {
        if (!s_read_revealed) {
            if (ev == BSP_BTN_CLICK && btn == BSP_BTN_OK) {
                s_read_revealed = true;
                lv_label_set_text(s_body, SLOWLY_TXT_READ_REVEAL);
                if (s_hint) lv_label_set_text(s_hint, SLOWLY_TXT_READ_REVEAL_HINT);
                play_read = true;
            }
        } else if (ev == BSP_BTN_CLICK && btn == BSP_BTN_UP) {
            (void)slowly_audio_play(s_index);
        } else if (ev == BSP_BTN_CLICK) {
            show_test_meaning();
        }
    } else if (s_screen == SCREEN_TEST_MEANING) {
        if (!s_meaning_revealed) {
            if (ev == BSP_BTN_CLICK) {
                s_meaning_revealed = true;
                render_meaning_reveal();
                slowly_voice_play(s_index);  // 显示中文时自动播中文语音
                if (s_hint) lv_label_set_text(s_hint, SLOWLY_TXT_MEANING_HINT);
            }
        } else if (ev == BSP_BTN_CLICK) {
            show_spell();
        }
    } else if (s_screen == SCREEN_SPELL) {
        const size_t len = strlen(slowly_words[s_index].word);
        if (ev == BSP_BTN_CLICK) {
            const int row = s_cursor < s_row0_count ? 0 : 1;
            const int base = row ? s_row0_count : 0;
            const int row_len = row ? s_row1_count : s_row0_count;
            int col = s_cursor - base;
            if (btn == BSP_BTN_UP) {
                col = (col + row_len - 1) % row_len;
                s_cursor = base + col;
                render_spell_cursor();
            } else if (btn == BSP_BTN_DOWN) {
                col = (col + 1) % row_len;
                s_cursor = base + col;
                render_spell_cursor();
            } else if ((size_t)s_placed_count < len) {
                s_placed[s_placed_count++] = s_tiles[s_cursor];
                render_slots();
                if ((size_t)s_placed_count == len) submit_spell();
            }
        } else if (btn == BSP_BTN_DOWN && s_row1_count > 0) {
            const int row = s_cursor < s_row0_count ? 0 : 1;
            const int target = row ? 0 : 1;
            const int base = target ? s_row0_count : 0;
            const int row_len = target ? s_row1_count : s_row0_count;
            int col = s_cursor - (row ? s_row0_count : 0);
            if (col >= row_len) col = row_len - 1;
            s_cursor = base + col;
            render_spell_cursor();
        } else if (btn == BSP_BTN_OK) {
            if (s_placed_count > 0) {
                s_placed_count--;
                render_slots();
            }
        }
    } else if (s_screen == SCREEN_COMPLETE) {
        if (ev == BSP_BTN_CLICK) {
            if (btn == BSP_BTN_UP) {
                s_complete_choice = 0;
                render_complete();
            } else if (btn == BSP_BTN_DOWN) {
                s_complete_choice = 1;
                render_complete();
            } else if (s_complete_choice == 0) {
                (void)slowly_progress_store_reset();
                s_index = slowly_word_count
                              ? (uint16_t)(esp_random() % slowly_word_count)
                              : 0;
                show_study();
                ESP_LOGI(TAG, "重新开始: 进度已清零");
            } else {
                show_version();
            }
        }
    } else if (s_screen == SCREEN_VERSION) {
        if (ev == BSP_BTN_CLICK) show_complete();
    } else {  // SCREEN_FEEDBACK
        if (ev == BSP_BTN_CLICK) {
            if (btn == BSP_BTN_UP) {
                s_feedback_choice = 0;
                render_feedback();
            } else if (btn == BSP_BTN_DOWN) {
                s_feedback_choice = 1;
                render_feedback();
            } else {
                if (s_feedback_choice == 0) {
                    slowly_progress_t *p = slowly_progress_store_get();
                    slowly_progress_on_result(p, s_index, SLOWLY_RESULT_NEXT);
                    (void)slowly_progress_store_save();
                    advance_to_next_word();
                } else {
                    show_study();
                }
            }
        } else if (btn == BSP_BTN_OK) {
            show_study();
        }
    }

    if (go_settings) {
        show_settings();
        s_click_block_until = esp_timer_get_time() + 400000;
    }
    if (go_timer) {
        show_timer();
        s_click_block_until = esp_timer_get_time() + 400000;
    }
    if (go_volume) {
        show_volume();
        s_click_block_until = esp_timer_get_time() + 400000;
    }
    if (go_test_read) {
        slowly_alarm_stop();
        show_test_read();
        if (ev == BSP_BTN_LONG) s_click_block_until = esp_timer_get_time() + 400000;
    }
    if (go_study) {
        slowly_alarm_stop();
        show_study();
        if (ev == BSP_BTN_LONG) s_click_block_until = esp_timer_get_time() + 400000;
    }
    if (ev == BSP_BTN_LONG) s_wait_release = true;
    bsp_lvgl_unlock();

    if (stop_alarm) slowly_alarm_stop();
    if (go_pause) enter_pause();
    if (go_resleep) enter_resleep();
    if (go_sleep) enter_sleep();

    if (play_read) {
        vTaskDelay(pdMS_TO_TICKS(250));
        if (!slowly_audio_play(s_index) && s_screen == SCREEN_TEST_READ) {
            if (bsp_lvgl_lock(300)) {
                char ipa[64];
                snprintf(ipa, sizeof ipa, "/%s/", slowly_words[s_index].ipa);
                lv_label_set_text(s_body, ipa);
                if (s_hint) lv_label_set_text(s_hint, SLOWLY_TXT_CONTINUE_HINT);
                bsp_lvgl_unlock();
            }
        }
    }
}





