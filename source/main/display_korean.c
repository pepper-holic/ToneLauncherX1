/*
 Korean for buttons, questions and messages, the help is in display_help.c. Names of effects and parameters stay English.
 After adding text, run fonts/generate.py: the font only holds the characters used in the display files.
*/

#include "sdkconfig.h"
#include "display_korean.h"


#include <string.h>
#include "lvgl.h"
#include "screens.h"
#include "ui_language.h"
#include "fonts/ui_fonts.h"

typedef struct
{
    const char* english;
    const char* korean;
} tTranslation;

static const tTranslation Translations[] =
{
    {"Preset Description...", "프리셋 설명..."},

    // menu, preset list and performance mode
    {"List", "목록"},
    {"Settings", "설정"},
    {"Help", "도움말"},
    {"About", "정보"},
    {"Device", "기기"},
    {"LCD Pixel Clock", "LCD 픽셀 클록"},
    {"Reset All Settings", "모든 설정 초기화"},
    {"Knobs", "노브"},
    {"Graph", "그래프"},
    {"The heights are an estimate", "높이는 추정값"},
    {"The length and shape are an estimate", "울림 길이와 모양은 추정값"},
    {"dB is an estimate", "dB는 추정값"},
    {"The dashed part is an estimate", "점선은 추정 (Ratio 비공개)"},
    {"Select Preset", "프리셋 선택"},
    {"Close", "닫기"},
    {"Slide up or down", "위아래로 밀기"},
    {"Favorites", "즐겨찾기"},
    {"No favorites yet. Tap a star in the list.", "즐겨찾기가 없습니다. 목록에서 별을 눌러 추가하세요."},
    {"Perform", "공연 모드"},
    {"Previous", "이전"},
    {"Next", "다음"},
    {"Hold to exit", "길게 눌러 나가기"},
    {"Lock", "화면 잠금"},
    {"Locked. Hold to unlock", "잠겼습니다. 길게 눌러 풀기"},
    {"Setlist", "세트리스트"},
    {"Start", "시작"},
    {"Stop", "끝내기"},
    {"Clear", "비우기"},
    {"Last one", "마지막"},
    {"Tap the presets on the right\nin the order you play them.", "연주할 순서대로\n오른쪽의 프리셋을 누르세요."},
    {"Clear the setlist?", "세트리스트를 비울까요?"},
    {"The presets themselves stay.", "프리셋은 그대로입니다."},
    {"The setlist is empty", "세트리스트가 비어 있습니다"},
    {"The setlist is full", "세트리스트가 가득 찼습니다"},
    {"Cancel", "취소"},
    {"Reset", "초기화"},
    {"What should be reset?", "무엇을 초기화할까요?"},
    {"It gets the tone back that you saved.\nIf you never saved it, the one the controller saw first.",
     "저장해 둔 톤으로 돌아갑니다.\n저장한 적이 없으면 컨트롤러가 처음 본 톤입니다."},
    {"Tone saved", "톤을 저장했습니다"},
    {"No first value", "초기값이 없습니다"},
    {"Preset changed. Try again.", "프리셋이 바뀌었습니다. 다시 해 주세요."},
    {"%s only", "%s만"},
    {"The whole preset", "이 프리셋 전체"},
    {"No original tone yet", "저장된 처음 톤이 없습니다"},
    {"Reset all settings?", "설정을 모두 초기화할까요?"},
    {"Settings, favorites, setlist and texts return to default, then it restarts.\nTones in the pedal stay.",
     "설정, 즐겨찾기, 세트리스트, 설명을 지우고 다시 시작합니다.\n페달의 톤은 그대로입니다."},
    {"Undo", "되돌리기"},
    {"Undo tone changes?", "톤을 되돌릴까요?"},
    {"Returns this preset to the tone it had when it was selected.", "프리셋을 골랐을 때의 톤으로 돌아갑니다."},

    // scenes and microphones
    {"Empty", "비어 있음"},
    {"In use", "사용 중"},
    {"Saved", "저장됨"},
    {"Changed", "수정됨"},
    {"Nothing saved here yet", "아직 저장한 톤이 없습니다"},
    {"Save this tone where?", "이 톤을 어디에 저장할까요?"},
    {"A tone that is there already is replaced.", "이미 있던 톤은 지금 톤으로 바뀝니다."},
    {"As the tone for a reset", "초기화하면 돌아올 톤으로 저장"},
    {"Replace this scene?", "이 Scene을 바꿀까요?"},
    {"The saved tone is replaced by the current one.", "저장된 톤이 지금 톤으로 바뀝니다."},
    {"Save", "저장"},
    {"Picture", "그림"},
    {"By name", "이름으로"},
    {"Clean", "클린"},
    {"Crunch", "크런치"},
    {"High Gain", "하이게인"},
    {"Bass Amps", "베이스"},
    {"Pedals", "페달"},
    {"Mics only work with the VIR cabinet.", "마이크는 Cab이 VIR일 때만\n소리에 반영됩니다."},
    {"Switch to VIR", "VIR로 바꾸기"},

    // messages
    {"Not saved", "저장하지 못했습니다"},
    {"The tone is still loading. Try again.", "톤을 불러오는 중입니다. 다시 눌러 주세요."},
    {"Connect the pedal first", "페달을 먼저 연결해 주세요"},
    {"Keep holding to reset the settings", "계속 누르면 설정이 초기화됩니다"},
    {"The pedal doesn't respond", "페달이 응답하지 않습니다"},
    {"Connected to WiFi", "WiFi에 연결했습니다"},
    {"Scene saved", "Scene을 저장했습니다"},
    {"Scene not saved", "Scene을 저장하지 못했습니다"},
    {"Hold to save the current tone here", "길게 누르면 지금 톤을 저장합니다"},
    {"Volume is already at its maximum", "Volume이 이미 최대입니다"},
    {"Tone restored", "톤을 되돌렸습니다"},
    {"Nothing to restore", "되돌릴 톤이 없습니다"},
    {"Back Up All Tones", "전체 톤 백업"},
    {"Restore from Backup", "백업에서 복원"},
    {"Back up all tones?", "모든 톤을 백업할까요?"},
    {"Saves the knobs and effects of all 20 presets.\nTone models are left out, the previous backup is replaced.",
     "프리셋 20개의 노브와 이펙트를 저장합니다.\nTone Model은 빠지고, 이전 백업은 지워집니다."},
    {"Back Up", "백업"},
    {"Restore this preset?", "이 프리셋을 복원할까요?"},
    {"Changes the knobs and effects of this preset to those of the backup.", "노브와 이펙트가 백업한 값으로 바뀝니다."},
    {"Restore", "복원"},
    {"No backup yet", "아직 백업이 없습니다"},
    {"Reading the tones...", "톤을 읽는 중입니다..."},
    {"Tones backed up", "톤을 백업했습니다"},
    {"Tones not backed up", "톤을 백업하지 못했습니다"},
    {"Reset failed", "초기화하지 못했습니다"},
    {"Restarted: the voltage was too low", "전압이 낮아져 다시 켜졌습니다"},
    {"Restarted after an error", "오류로 다시 켜졌습니다"},

    // tones that differ
    {"The tone of this preset is different", "이 프리셋의 톤이 달라졌습니다"},
    {"It was changed without this controller.", "컨트롤러 없이 바뀌었습니다. 어느 톤을 쓸까요?"},
    {"Pedal Tone", "페달 톤"},
    {"Controller Tone", "컨트롤러 톤"},
    {"Pedal Tone, Update Scenes Too", "페달 톤 + Scene에도 반영"},
    {"Later", "나중에"},
    {"Another preset is here now", "다른 프리셋으로 바뀌었습니다"},
    {"Its scenes were saved for the preset before.\nClear them?", "저장된 Scene은 이전 프리셋의 것입니다.\n지울까요?"},
    {"Keep Scenes", "그대로 두기"},
    {"Clear Scenes", "Scene 지우기"},
    {"If Tones Differ", "톤이 다를 때"},
    {"When the tones are different", "톤이 서로 다를 때"},
    {"For presets that were changed without this controller.\nWhich tone do you want to use?",
     "컨트롤러 없이 바뀐 프리셋에서\n어느 톤을 쓸지 고르세요."},
    {"Ask", "물어보기"},
    {"The backup is of another preset", "다른 프리셋의 백업입니다"},
    {"The backup is of this preset, that was here before.", "백업할 때 이 자리에 있던 프리셋입니다."},
    {"Restore Anyway", "그래도 복원"}
};

const char* ui_text(const char* english)
{
    if (ui_language_is_english())
    {
        return english;
    }

    for (size_t index = 0; index < sizeof(Translations) / sizeof(Translations[0]); index++)
    {
        if (strcmp(english, Translations[index].english) == 0)
        {
            return Translations[index].korean;
        }
    }

    return english;
}

void display_korean_init(void)
{
    lv_textarea_set_placeholder_text(objects.ui_preset_details_text_area, ui_text("Preset Description..."));
    lv_obj_set_style_text_font(objects.ui_preset_details_text_area, &ui_font_korean_24, LV_PART_TEXTAREA_PLACEHOLDER);
}
