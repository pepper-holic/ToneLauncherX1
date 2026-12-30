/*
 Short manual of each screen, in a popup.
 The text is in display_help_korean.c and display_help_english.c.
*/

#include "sdkconfig.h"
#include "board_name.h"


#include "esp_app_desc.h"
#include "lvgl.h"
#include "display_dialog.h"
#include "display_help.h"
#include "display_help_pages.h"
#include "display_widgets.h"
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

static void open_page(const tHelpPage* page)
{
    lv_obj_t* card = display_dialog_create();

    if (card == NULL)
    {
        return;
    }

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
        open_page(ui_language_is_english() ? &HelpPagesEnglish[id] : &HelpPagesKorean[id]);
    }
}

void display_about_open(void)
{
    const char* version = esp_app_get_description()->version;
    const tHelpPage korean = {"톤발사대X1", {
        {"버전", version},
        {"기기", "ToneX One, " DISPLAY_BOARD_NAME},
        {"포크", "Tonex Controller (Greg Smith)"},
        {"라이선스", "Apache License 2.0"},
        {"글꼴", "Pretendard, SIL OFL 1.1"},
        {"상표", "TONEX는 IK Multimedia의 등록 상표이며, 이 제품은 IK Multimedia와 관계가 없음"}}};
    const tHelpPage english = {"Tone Launcher X1", {
        {"Version", version},
        {"Devices", "ToneX One, " DISPLAY_BOARD_NAME},
        {"Fork of", "Tonex Controller (Greg Smith)"},
        {"License", "Apache License 2.0"},
        {"Font", "Pretendard, SIL OFL 1.1"},
        {"Trademark", "TONEX is a registered trademark of IK Multimedia. This product is not related to IK Multimedia"}}};

    open_page(ui_language_is_english() ? &english : &korean);
}
