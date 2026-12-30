// Notes down where the program crashed, right before the restart. The linker puts this in front of
// esp_panic_handler, see CMakeLists.txt. Interrupts are off and the flash may not be readable here
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include "esp_debug_helpers.h"
#include "esp_cpu_utils.h"
#include "esp_timer.h"
#include "esp_private/cache_utils.h"
#include "esp_private/panic_internal.h"
#include "xtensa_context.h"
#include "crash_record.h"

#define MICROSECONDS    1000000

extern bool g_panic_abort;
extern char* g_panic_abort_details;

void __real_esp_panic_handler(panic_info_t* info);
void __wrap_esp_panic_handler(panic_info_t* info);

static void IRAM_ATTR copy_text(char* target, const char* text, uint32_t size)
{
    uint32_t length = 0;

    for (; (text != NULL) && (length < size - 1) && (text[length] != 0); length++)
    {
        target[length] = ((text[length] >= ' ') && (text[length] <= '~')) ? text[length] : ' ';
    }
    target[length] = 0;
}

static void IRAM_ATTR note_calls(const XtExcFrame* context)
{
    esp_backtrace_frame_t frame = {.pc = context->pc, .sp = context->a1, .next_pc = context->a0, .exc_frame = context};

    crash_caught.addresses[0] = esp_cpu_process_stack_pc(frame.pc);
    for (uint8_t index = 1; (index < CRASH_DEPTH) && (frame.next_pc != 0) && esp_backtrace_get_next_frame(&frame); index++)
    {
        crash_caught.addresses[index] = esp_cpu_process_stack_pc(frame.pc);
    }
}

void IRAM_ATTR __wrap_esp_panic_handler(panic_info_t* info)
{
    if (crash_record_is_ready())
    {
        // counts as noted first, so that a crash in here can't come back to this place
        crash_caught.state = 0;
        crash_caught.seconds = (uint32_t)(esp_timer_get_time() / MICROSECONDS);
        copy_text(crash_caught.reason, (g_panic_abort && (g_panic_abort_details != NULL)) ? g_panic_abort_details : info->reason, sizeof(crash_caught.reason));
        if (spi_flash_cache_enabled())
        {
            // this function is in the flash
            TaskHandle_t task = xTaskGetCurrentTaskHandleForCore(info->core);
            copy_text(crash_caught.task, (task != NULL) ? pcTaskGetName(task) : NULL, sizeof(crash_caught.task));
        }
        note_calls((const XtExcFrame*)info->frame);
        crash_record_close();
    }
    __real_esp_panic_handler(info);
}
