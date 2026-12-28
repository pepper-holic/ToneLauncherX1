// The firmware update over WiFi, with everything that can go wrong. The old firmware must stay bootable. Exit code 0 on success
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "firmware_update.h"

#define FILE_SIZE       10000
#define BOARD_OFFSET    288
#define FLASH_SIZE      20000

static int failures;
static esp_err_t (*post_handler)(httpd_req_t*);
static esp_err_t (*get_handler)(httpd_req_t*);
static void (*timer_callback)(void*);

static char file[FLASH_SIZE + 1];
static char flash[FLASH_SIZE];
static struct
{
    size_t sent;
    size_t written;
    size_t lose_at;             // connection breaks after so many bytes
    int timeouts;               // before the next data
    int piece;                  // bytes in one part
    bool has_header;
    bool write_fails;
    bool image_is_bad;
    bool begin_fails;
    bool is_open;
    bool boots_new;
    bool restarts;
    bool is_confirmed;
    char status[40];
    char text[256];
} state;

static const esp_partition_t Target = {.size = FLASH_SIZE, .label = "app1"};

const esp_app_desc_t* esp_app_get_description(void) { static const esp_app_desc_t app = {"1.2"}; return &app; }
const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t* from) { return &Target; }
esp_err_t esp_ota_abort(esp_ota_handle_t handle) { state.is_open = false; return ESP_OK; }
esp_err_t esp_ota_set_boot_partition(const esp_partition_t* partition) { state.boots_new = true; return ESP_OK; }
esp_err_t esp_ota_mark_app_valid_cancel_rollback(void) { state.is_confirmed = true; return ESP_OK; }
esp_err_t esp_timer_start_once(esp_timer_handle_t timer, uint64_t time_us) { return ESP_OK; }
void control_save_user_data(uint8_t reboot) { state.restarts = reboot != 0; }

esp_err_t esp_timer_create(const esp_timer_create_args_t* args, esp_timer_handle_t* timer)
{
    timer_callback = args->callback;
    return ESP_OK;
}

esp_err_t esp_ota_begin(const esp_partition_t* partition, size_t size, esp_ota_handle_t* handle)
{
    state.is_open = !state.begin_fails;
    return state.begin_fails ? ESP_FAIL : ESP_OK;
}

esp_err_t esp_ota_write(esp_ota_handle_t handle, const void* data, size_t size)
{
    if (state.write_fails || (state.written + size > sizeof(flash)))
    {
        return ESP_FAIL;
    }
    memcpy(&flash[state.written], data, size);
    state.written += size;
    return ESP_OK;
}

esp_err_t esp_ota_end(esp_ota_handle_t handle)
{
    state.is_open = false;
    return state.image_is_bad ? ESP_FAIL : ESP_OK;
}

esp_err_t httpd_register_uri_handler(httpd_handle_t server, const httpd_uri_t* uri)
{
    *((uri->method == HTTP_POST) ? &post_handler : &get_handler) = uri->handler;
    return ESP_OK;
}

esp_err_t httpd_resp_set_status(httpd_req_t* req, const char* status) { snprintf(state.status, sizeof(state.status), "%s", status); return ESP_OK; }
esp_err_t httpd_resp_set_type(httpd_req_t* req, const char* type) { return ESP_OK; }
esp_err_t httpd_resp_set_hdr(httpd_req_t* req, const char* name, const char* value) { return ESP_OK; }
esp_err_t httpd_resp_sendstr(httpd_req_t* req, const char* text) { snprintf(state.text, sizeof(state.text), "%s", text); return ESP_OK; }
size_t httpd_req_get_hdr_value_len(httpd_req_t* req, const char* name) { return state.has_header ? 1 : 0; }

int httpd_req_recv(httpd_req_t* req, char* buffer, size_t length)
{
    if (state.timeouts > 0)
    {
        state.timeouts--;
        return HTTPD_SOCK_ERR_TIMEOUT;
    }
    if (state.sent >= state.lose_at)
    {
        return 0;
    }
    length = (length < (size_t)state.piece) ? length : (size_t)state.piece;
    length = (length < req->content_len - state.sent) ? length : req->content_len - state.sent;
    memcpy(buffer, &file[state.sent], length);
    state.sent += length;
    return (int)length;
}

static void check(bool passed, const char* name)
{
    printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    failures += passed ? 0 : 1;
}

static void prepare(void)
{
    static const char Board[32] = "TXNKWaveshare 4.3B";

    memset(&state, 0, sizeof(state));
    state.has_header = true;
    state.piece = 1436;
    state.lose_at = SIZE_MAX;
    for (size_t index = 0; index < sizeof(file); index++)
    {
        file[index] = (char)(index * 7);
    }
    file[0] = (char)0xE9;
    memcpy(&file[BOARD_OFFSET], Board, sizeof(Board));
}

static void post(size_t size)
{
    httpd_req_t request = {.content_len = size};
    post_handler(&request);
}

static bool is_refused(void)
{
    return !state.boots_new && !state.restarts && !state.is_open && (strncmp(state.status, "200", 3) != 0);
}

int main(void)
{
    firmware_update_register(NULL);

    prepare();
    post(FILE_SIZE);
    check(state.boots_new && state.restarts && (state.written == FILE_SIZE) && (memcmp(file, flash, FILE_SIZE) == 0), "a good file is written and started");

    prepare();
    state.piece = 1;
    state.timeouts = 3;
    post(FILE_SIZE);
    check(state.boots_new && (memcmp(file, flash, FILE_SIZE) == 0), "slow WiFi, single bytes");

    prepare();
    state.lose_at = 5000;
    post(FILE_SIZE);
    check(is_refused(), "connection lost in the middle");

    prepare();
    state.lose_at = 0;
    post(FILE_SIZE);
    check(is_refused() && (state.written == 0), "connection lost at once");

    prepare();
    state.timeouts = 100;
    post(FILE_SIZE);
    check(is_refused(), "nothing arrives any more");

    prepare();
    file[BOARD_OFFSET + 4] = 'X';
    post(FILE_SIZE);
    check(is_refused() && (state.written == 0), "firmware of another board");

    prepare();
    file[0] = 'P';
    post(FILE_SIZE);
    check(is_refused() && (state.written == 0), "a file that is no firmware");

    prepare();
    post(FLASH_SIZE + 1);
    check(is_refused() && (state.sent == 0), "too large");

    prepare();
    post(100);
    check(is_refused() && (state.sent == 0), "too small");

    prepare();
    state.has_header = false;
    post(FILE_SIZE);
    check(is_refused() && (state.sent == 0), "sent by another web site");

    prepare();
    state.write_fails = true;
    post(FILE_SIZE);
    check(is_refused(), "flash can't be written");

    prepare();
    state.image_is_bad = true;
    post(FILE_SIZE);
    check(is_refused(), "damaged file");

    prepare();
    state.begin_fails = true;
    post(FILE_SIZE);
    check(is_refused(), "right after an update");

    httpd_req_t request = {0};
    get_handler(&request);
    check(strcmp(state.text, "{\"version\":\"1.2\",\"board\":\"Waveshare 4.3B\",\"max_size\":20000}") == 0, "information for the web page");

    firmware_update_confirm_later();
    check((timer_callback != NULL) && !state.is_confirmed, "new firmware is not confirmed at once");
    if (timer_callback != NULL)
    {
        timer_callback(NULL);
    }
    check(state.is_confirmed, "but after a while");

    printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
