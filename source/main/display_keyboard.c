#include "sdkconfig.h"


#include <string.h>
#include "lvgl.h"
#include "display_keyboard.h"
#include "display_widgets.h"
#include "fonts/ui_fonts.h"
#include "hangul_input.h"
#include "ui_language.h"

#define MODE_ENGLISH        LV_KEYBOARD_MODE_TEXT_LOWER
#define MODE_ENGLISH_SHIFT  LV_KEYBOARD_MODE_TEXT_UPPER
#define MODE_KOREAN         LV_KEYBOARD_MODE_USER_1
#define MODE_KOREAN_SHIFT   LV_KEYBOARD_MODE_USER_2
#define KEY_KOREAN          "한글"
#define KEY_ENGLISH         "영어"
#define KEY_SIGNS           "1#"
#define KEY_BACK            LV_SYMBOL_LOOP      // from the signs to the letters
#define KEY_SHIFT           LV_SYMBOL_UP
#define SYMBOL_BYTE         0xEF                // the first of all icons, they are never typed
#define NOT_COMPOSING       UINT32_MAX
#define LETTER_LENGTH       4

#define MODE_KEY(width)     (LV_KEYBOARD_CTRL_BTN_FLAGS | (width))
#define GRAY_KEY(width)     (LV_BTNMATRIX_CTRL_CHECKED | (width))
#define LAST_ROW(other)     KEY_SIGNS, other, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_KEYBOARD, LV_SYMBOL_OK, ""
#define LAST_ROW_CONTROLS   MODE_KEY(3), MODE_KEY(3), GRAY_KEY(2), 8, GRAY_KEY(2), MODE_KEY(3), MODE_KEY(3)

static const char* KoreanMap[] = {"ㅂ", "ㅈ", "ㄷ", "ㄱ", "ㅅ", "ㅛ", "ㅕ", "ㅑ", "ㅐ", "ㅔ", "\n", "ㅁ", "ㄴ", "ㅇ", "ㄹ", "ㅎ", "ㅗ", "ㅓ", "ㅏ", "ㅣ", "\n",
    KEY_SHIFT, "ㅋ", "ㅌ", "ㅊ", "ㅍ", "ㅠ", "ㅜ", "ㅡ", ".", LV_SYMBOL_BACKSPACE, "\n", LAST_ROW(KEY_ENGLISH)};
static const char* KoreanShiftMap[] = {"ㅃ", "ㅉ", "ㄸ", "ㄲ", "ㅆ", "ㅛ", "ㅕ", "ㅑ", "ㅒ", "ㅖ", "\n", "ㅁ", "ㄴ", "ㅇ", "ㄹ", "ㅎ", "ㅗ", "ㅓ", "ㅏ", "ㅣ", "\n",
    KEY_SHIFT, "ㅋ", "ㅌ", "ㅊ", "ㅍ", "ㅠ", "ㅜ", "ㅡ", ".", LV_SYMBOL_BACKSPACE, "\n", LAST_ROW(KEY_ENGLISH)};
static const char* EnglishMap[] = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "\n", "a", "s", "d", "f", "g", "h", "j", "k", "l", "\n",
    KEY_SHIFT, "z", "x", "c", "v", "b", "n", "m", ".", LV_SYMBOL_BACKSPACE, "\n", LAST_ROW(KEY_KOREAN)};
static const char* EnglishShiftMap[] = {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "\n", "A", "S", "D", "F", "G", "H", "J", "K", "L", "\n",
    KEY_SHIFT, "Z", "X", "C", "V", "B", "N", "M", ".", LV_SYMBOL_BACKSPACE, "\n", LAST_ROW(KEY_KOREAN)};
static const char* SignMap[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "\n", "-", "_", "/", ":", ";", "(", ")", "&", "@", "\n",
    "+", "=", "%", "#", "*", "?", "!", "'", ",", LV_SYMBOL_BACKSPACE, "\n",
    KEY_BACK, LV_SYMBOL_LEFT, " ", LV_SYMBOL_RIGHT, LV_SYMBOL_KEYBOARD, LV_SYMBOL_OK, ""};

static const lv_btnmatrix_ctrl_t LetterControls[] = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    MODE_KEY(3), 2, 2, 2, 2, 2, 2, 2, GRAY_KEY(2), GRAY_KEY(3), LAST_ROW_CONTROLS};
static const lv_btnmatrix_ctrl_t SignControls[] = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, GRAY_KEY(3), MODE_KEY(6), GRAY_KEY(2), 8, GRAY_KEY(2), MODE_KEY(3), MODE_KEY(3)};

static lv_obj_t* keys;                              // the one that is typed on, its user data is the length of the text
static uint32_t composed_until = NOT_COMPOSING;     // the cursor position behind the letter that can still change
static lv_keyboard_mode_t letters = MODE_ENGLISH;   // before the signs

static size_t get_max_length(void)
{
    return (size_t)(uintptr_t)lv_obj_get_user_data(keys);
}

static void use_keyboard(lv_obj_t* keyboard)
{
    if (keys != keyboard)
    {
        keys = keyboard;
        composed_until = NOT_COMPOSING;
    }
}

static void set_mode(lv_keyboard_mode_t mode)
{
    if (lv_keyboard_get_mode(keys) != mode)
    {
        lv_keyboard_set_mode(keys, mode);
    }
}

// true if the key only changes the keyboard
static bool switch_keys(const char* text)
{
    lv_keyboard_mode_t mode = lv_keyboard_get_mode(keys);

    if (strcmp(text, KEY_SIGNS) == 0)
    {
        letters = ((mode == MODE_KOREAN) || (mode == MODE_KOREAN_SHIFT)) ? MODE_KOREAN : MODE_ENGLISH;
        set_mode(LV_KEYBOARD_MODE_SPECIAL);
    }
    else if (strcmp(text, KEY_BACK) == 0)
    {
        set_mode(letters);
    }
    else if (strcmp(text, KEY_KOREAN) == 0)
    {
        set_mode(MODE_KOREAN);
    }
    else if (strcmp(text, KEY_ENGLISH) == 0)
    {
        set_mode(MODE_ENGLISH);
    }
    else if (strcmp(text, KEY_SHIFT) == 0)
    {
        static const lv_keyboard_mode_t Others[] = {[MODE_ENGLISH] = MODE_ENGLISH_SHIFT, [MODE_ENGLISH_SHIFT] = MODE_ENGLISH,
            [MODE_KOREAN] = MODE_KOREAN_SHIFT, [MODE_KOREAN_SHIFT] = MODE_KOREAN};
        set_mode(Others[mode]);
    }
    else
    {
        return false;
    }
    return true;
}

// shift is for one letter
static void leave_shift(void)
{
    lv_keyboard_mode_t mode = lv_keyboard_get_mode(keys);

    if ((mode == MODE_ENGLISH_SHIFT) || (mode == MODE_KOREAN_SHIFT))
    {
        set_mode((mode == MODE_KOREAN_SHIFT) ? MODE_KOREAN : MODE_ENGLISH);
    }
}

static uint32_t read_letter(const char* text)
{
    uint32_t next = 0;

    return _lv_txt_encoded_next(text, &next);
}

static void add_letter(lv_obj_t* area, uint32_t letter)
{
    // all of them take three bytes
    char text[LETTER_LENGTH] = {(char)(0xE0 | (letter >> 12)), (char)(0x80 | ((letter >> 6) & 0x3F)), (char)(0x80 | (letter & 0x3F)), 0};

    lv_textarea_add_text(area, text);
}

// the one that can still change, or 0
static uint32_t get_composed(lv_obj_t* area)
{
    uint32_t cursor = lv_textarea_get_cursor_pos(area);

    if ((cursor == 0) || (cursor != composed_until))
    {
        return 0;
    }
    const char* text = lv_textarea_get_text(area);
    return read_letter(&text[_lv_txt_encoded_get_byte_id(text, cursor - 1)]);
}

static void type_korean(lv_obj_t* area, uint32_t key)
{
    uint32_t before = get_composed(area);
    uint32_t result[2];
    int count = hangul_add(before, key, result);
    size_t length = strlen(lv_textarea_get_text(area)) + (size_t)(count - ((before != 0) ? 1 : 0)) * (LETTER_LENGTH - 1);

    if (length > get_max_length())
    {
        return;
    }
    if (before != 0)
    {
        lv_textarea_del_char(area);
    }
    for (int index = 0; index < count; index++)
    {
        add_letter(area, result[index]);
    }
    composed_until = lv_textarea_get_cursor_pos(area);
}

// true if only a part of the letter went away
static bool take_back(lv_obj_t* area)
{
    uint32_t composed = get_composed(area);
    uint32_t rest = (composed != 0) ? hangul_remove(composed) : 0;

    if (rest == 0)
    {
        return false;
    }
    lv_textarea_del_char(area);
    add_letter(area, rest);
    return true;
}

static void key_pressed(lv_event_t* e)
{
    use_keyboard(lv_event_get_target(e));
    lv_obj_t* area = lv_keyboard_get_textarea(keys);
    uint16_t button = lv_btnmatrix_get_selected_btn(keys);
    const char* text = (button == LV_BTNMATRIX_BTN_NONE) ? NULL : lv_btnmatrix_get_btn_text(keys, button);

    if ((text == NULL) || (area == NULL) || switch_keys(text))
    {
        return;
    }
    if (hangul_is_key(read_letter(text)))
    {
        type_korean(area, read_letter(text));
        leave_shift();
        return;
    }
    if ((strcmp(text, LV_SYMBOL_BACKSPACE) == 0) && take_back(area))
    {
        return;
    }

    composed_until = NOT_COMPOSING;
    bool is_icon = (uint8_t)text[0] == SYMBOL_BYTE;
    if (is_icon || (strlen(lv_textarea_get_text(area)) + strlen(text) <= get_max_length()))
    {
        lv_keyboard_def_event_cb(e);
    }
    if (!is_icon)
    {
        leave_shift();
    }
}

// the key under the finger
static void style_pressed(lv_style_selector_t state)
{
    lv_obj_set_style_bg_color(keys, lv_color_hex(COLOR_ACCENT), LV_PART_ITEMS | state);
    lv_obj_set_style_bg_opa(keys, LV_OPA_COVER, LV_PART_ITEMS | state);
    lv_obj_set_style_text_color(keys, lv_color_hex(COLOR_ON_LIGHT), LV_PART_ITEMS | state);
    lv_obj_set_style_color_filter_opa(keys, LV_OPA_TRANSP, LV_PART_ITEMS | state);
}

void display_keyboard_reset(lv_obj_t* keyboard)
{
    lv_keyboard_mode_t mode = ui_language_is_english() ? MODE_ENGLISH : MODE_KOREAN;

    if (keys == keyboard)
    {
        composed_until = NOT_COMPOSING;
    }
    if (lv_keyboard_get_mode(keyboard) != mode)
    {
        lv_keyboard_set_mode(keyboard, mode);
    }
}

void display_keyboard_init(lv_obj_t* keyboard, size_t max_bytes)
{
    use_keyboard(keyboard);
    lv_obj_set_user_data(keys, (void*)(uintptr_t)max_bytes);

    lv_keyboard_set_map(keys, MODE_ENGLISH, EnglishMap, LetterControls);
    lv_keyboard_set_map(keys, MODE_ENGLISH_SHIFT, EnglishShiftMap, LetterControls);
    lv_keyboard_set_map(keys, MODE_KOREAN, KoreanMap, LetterControls);
    lv_keyboard_set_map(keys, MODE_KOREAN_SHIFT, KoreanShiftMap, LetterControls);
    lv_keyboard_set_map(keys, LV_KEYBOARD_MODE_SPECIAL, SignMap, SignControls);
    lv_obj_set_style_text_font(keys, &ui_font_korean_20, LV_PART_ITEMS);

    style_pressed(LV_STATE_PRESSED);
    style_pressed(LV_STATE_PRESSED | LV_STATE_CHECKED);

    lv_obj_remove_event_cb(keys, lv_keyboard_def_event_cb);
    lv_obj_add_event_cb(keys, key_pressed, LV_EVENT_VALUE_CHANGED, NULL);
    display_keyboard_reset(keyboard);
}
