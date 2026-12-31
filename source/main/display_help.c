/*
 Short manual of each screen, in a popup.
 The text is in display_help_korean.c and display_help_english.c.
*/

#include "sdkconfig.h"
#include "board_name.h"
#include <string.h>


#include "esp_app_desc.h"
#include "lvgl.h"
#include "display_dialog.h"
#include "display_help.h"
#include "display_help_pages.h"
#include "display_widgets.h"
#include "display_ws349.h"
#include "fonts/ui_fonts.h"
#include "ui_language.h"

#define NAME_WIDTH              136
#define TEXT_WIDTH              (DIALOG_WIDTH - 2 * DIALOG_PADDING - NAME_WIDTH)
#define LINE_GAP                12


static void create_text(lv_obj_t* row, const char* text, lv_coord_t width, uint32_t color)
{
    lv_obj_t* label = display_create_label(row, text, color);

    lv_obj_set_width(label, width);
    lv_obj_set_style_text_font(label, &ui_font_korean_20, LV_PART_MAIN);
}

#ifdef HAS_WS349_UI
// Construct both the labels and pages while About's local strings are valid.
static void turn_page(lv_event_t* e)
{
    lv_obj_t* pages = lv_event_get_user_data(e);
    int count = lv_obj_get_child_cnt(pages);
    int step = lv_obj_get_user_data(lv_event_get_target(e)) ? 1 : count - 1;
    for (int i = 0; i < count; ++i)
    {
        lv_obj_t* current = lv_obj_get_child(pages, i);
        if (lv_obj_has_flag(current, LV_OBJ_FLAG_HIDDEN)) continue;
        display_set_hidden(current, true);
        display_set_hidden(lv_obj_get_child(pages, (i + step) % count), false);
        break;
    }
}

static void strip_page(lv_obj_t* card, const tHelpPage* page)
{
    ws349_card(card, page->title, NULL);
    ws349_guard_button(ws349_key(card, 530, 5, 104, 44, "Close", display_dialog_close_clicked));
    lv_obj_t* pages = display_create_box(card, 0, 0, LV_HOR_RES, LV_VER_RES);
    int lines = 0;
    while (lines < HELP_MAX_LINES && page->lines[lines].name) ++lines;
    int count = (lines + 2) / 3;
    for (int i = 0; i < count; ++i)
    {
        lv_obj_t* group = display_create_box(pages, 0, 0, LV_HOR_RES, LV_VER_RES);
        display_set_hidden(group, i != 0);
        if (count > 1)
        {
            lv_obj_t* number = ws349_text(group, "", 296, 16, COLOR_SOFT);
            lv_label_set_text_fmt(number, "%d / %d", i+1, count);
        }
        for (int j = 0; j < 3 && 3*i+j < lines; ++j)
        {
            const tHelpLine* line = &page->lines[3*i+j];
            ws349_text(group, line->name, 14, 52 + j*39, COLOR_ACCENT);
            lv_obj_t* value = ws349_text(group, line->text, 173, 52 + j*39, COLOR_TEXT);
            lv_obj_set_width(value, strip_x(456));
            lv_obj_set_style_text_font(value, &strip_compact, 0);
        }
    }
    if (count > 1)
    {
        for (int i = 0; i < 2; ++i)
        {
            lv_obj_t* key = ws349_key(card, 364 + i*83, 5, 76, 44, i ? ">" : "<", turn_page);
            lv_obj_set_user_data(key, (void*)(uintptr_t)i);
            lv_obj_remove_event_cb(key, turn_page);
            lv_obj_add_event_cb(key, turn_page, LV_EVENT_CLICKED, pages);
            ws349_guard_button(key);
        }
    }
}
#endif

static void open_page(const tHelpPage* page)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

#ifdef HAS_WS349_UI
    if (ws349_active()) { strip_page(card, page); return; }
#endif
    lv_obj_t* column = display_create_box(card, 0, 0, DIALOG_WIDTH, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(column, DIALOG_PADDING, LV_PART_MAIN);
    lv_obj_set_style_pad_row(column, LINE_GAP, LV_PART_MAIN);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    display_style_title(display_create_label(column, page->title, COLOR_TEXT));

    for (uint32_t index = 0; (index < HELP_MAX_LINES) && (page->lines[index].name != NULL); index++)
    {
        lv_obj_t* row = display_create_box(column, 0, 0, NAME_WIDTH + TEXT_WIDTH, LV_SIZE_CONTENT);

        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        create_text(row, page->lines[index].name, NAME_WIDTH, COLOR_ACCENT);
        create_text(row, page->lines[index].text, TEXT_WIDTH, COLOR_SOFT);
    }

    display_dialog_style_quiet(display_create_button(card, "Close", DIALOG_WIDTH, DIALOG_BUTTON_HEIGHT, display_dialog_close_clicked));
}

void display_help_open(tHelpId id)
{
    if (id < HELP_COUNT)
    {
        bool en = ui_language_is_english();
        const tHelpPage* page = en ? &HelpPagesEnglish[id] : &HelpPagesKorean[id];
#ifdef HAS_WS349_UI
        if (ws349_active())
        {
            tHelpPage strip = {.title = page->title};
            int n = 0;
            for (int i = 0; i < HELP_MAX_LINES && page->lines[i].name; ++i)
            {
                tHelpLine line = page->lines[i];
                if (!strcmp(line.name, en ? "Graph" : "그래프")) continue;
                if (!strcmp(line.name, en ? "Knobs" : "노브"))
                    line.text = en ? "Drag up or down" : "위아래로 끌어서 조절";
                if (id == HELP_MAIN && i == 3)
                    line = (tHelpLine){en ? "More" : "더보기", en ? "Tap tempo, save and settings" : "탭 템포, 저장, 설정"};
                if (id == HELP_MICS && i == 0)
                    line = (tHelpLine){"X / Z", en ? "Center to edge / near to far" : "가운데에서 바깥으로 / 가까이에서 멀리"};
                strip.lines[n++] = line;
            }
            open_page(&strip);
            return;
        }
#endif
        open_page(page);
    }
}

void display_about_open(void)
{
    const char* version = esp_app_get_description()->version;
    const char* devices = "ToneX One, " DISPLAY_BOARD_NAME;
#ifdef HAS_WS349_UI
    if (ws349_active()) devices = "ToneX One, Waveshare 3.49";
#endif
    const tHelpPage korean = {"톤발사대X1", {
        {"버전", version},
        {"기기", devices},
        {"포크", "Tonex Controller (Greg Smith)"},
        {"라이선스", "Apache License 2.0"},
        {"글꼴", "Pretendard, SIL OFL 1.1"},
        {"상표", "TONEX는 IK Multimedia의 등록 상표이며, 이 제품은 IK Multimedia와 관계가 없음"}}};
    const tHelpPage english = {"Tone Launcher X1", {
        {"Version", version},
        {"Devices", devices},
        {"Fork of", "Tonex Controller (Greg Smith)"},
        {"License", "Apache License 2.0"},
        {"Font", "Pretendard, SIL OFL 1.1"},
        {"Trademark", "TONEX is a registered trademark of IK Multimedia. This product is not related to IK Multimedia"}}};

    open_page(ui_language_is_english() ? &english : &korean);
}
