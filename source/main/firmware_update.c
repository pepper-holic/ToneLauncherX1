#include "sdkconfig.h"
#include "board_name.h"


#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "esp_app_desc.h"
#include "esp_app_format.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "control.h"
#include "firmware_update.h"

#define CHUNK_SIZE              4096
#define MAX_TIMEOUTS            4           // of 5 seconds each
#define CONFIRM_AFTER_US        (15 * 1000 * 1000)
#define BOARD_MAGIC             0x4B4E5854
#define BOARD_NAME_LENGTH       28
// other sites can't send this header without permission
#define UPDATE_HEADER           "X-Tonex-Update"

typedef struct
{
    uint32_t magic;
    char board[BOARD_NAME_LENGTH];
} tBoardDescription;

// the linker puts it right behind the description of ESP-IDF, so it is at a fixed place in the file
#define BOARD_OFFSET            (sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t) + sizeof(esp_app_desc_t))
#define FIRST_BYTES             (BOARD_OFFSET + sizeof(tBoardDescription))
_Static_assert(BOARD_OFFSET == 288, "web/update.js reads the board from here");

static const __attribute__((used, section(".rodata_custom_desc"))) tBoardDescription ThisBoard =
{
    .magic = BOARD_MAGIC,
    .board = DISPLAY_BOARD_NAME,
};

static const char* TAG = "app_update";

static esp_err_t send_text(httpd_req_t* req, const char* status, const char* text)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_sendstr(req, text);
}

static esp_err_t info_handler(httpd_req_t* req)
{
    const esp_partition_t* target = esp_ota_get_next_update_partition(NULL);
    char text[128];

    snprintf(text, sizeof(text), "{\"version\":\"%s\",\"board\":\"%s\",\"max_size\":%u}", esp_app_get_description()->version,
        ThisBoard.board, (unsigned)((target != NULL) ? target->size : 0));
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, text);
}

// Fills the buffer, less only at the end of the file. Returns 0 if the connection is lost
static size_t receive(httpd_req_t* req, char* buffer, size_t wanted)
{
    size_t received = 0;
    int timeouts = 0;

    while (received < wanted)
    {
        int length = httpd_req_recv(req, &buffer[received], wanted - received);

        if ((length == HTTPD_SOCK_ERR_TIMEOUT) && (++timeouts < MAX_TIMEOUTS))
        {
            continue;
        }
        if (length <= 0)
        {
            return 0;
        }
        received += length;
        timeouts = 0;
    }
    return received;
}

static bool is_for_this_board(const char* start)
{
    return ((uint8_t)start[0] == ESP_IMAGE_HEADER_MAGIC) && (memcmp(&start[BOARD_OFFSET], &ThisBoard, sizeof(ThisBoard)) == 0);
}

// returns what went wrong, or NULL
static const char* write_firmware(httpd_req_t* req, const esp_partition_t* target, char* buffer)
{
    esp_ota_handle_t ota = 0;
    size_t left = req->content_len;
    bool has_started = false;

    while (left > 0)
    {
        size_t length = receive(req, buffer, (left < CHUNK_SIZE) ? left : CHUNK_SIZE);
        const char* problem = NULL;

        if (length == 0)
        {
            problem = "전송이 끊겼습니다";
        }
        else if (!has_started)
        {
            if (!is_for_this_board(buffer))
            {
                return "이 보드용 펌웨어 파일이 아닙니다";
            }
            if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &ota) != ESP_OK)
            {
                return "지금은 업데이트할 수 없습니다. 20초 뒤에 다시 해 보세요";
            }
            has_started = true;
        }

        if ((problem == NULL) && (esp_ota_write(ota, buffer, length) != ESP_OK))
        {
            problem = "저장하지 못했습니다";
        }
        if (problem != NULL)
        {
            if (has_started)
            {
                esp_ota_abort(ota);
            }
            return problem;
        }
        left -= length;
    }

    // checks the whole file
    if ((esp_ota_end(ota) != ESP_OK) || (esp_ota_set_boot_partition(target) != ESP_OK))
    {
        return "파일이 손상되었습니다";
    }
    return NULL;
}

static esp_err_t update_handler(httpd_req_t* req)
{
    const esp_partition_t* target = esp_ota_get_next_update_partition(NULL);

    if (httpd_req_get_hdr_value_len(req, UPDATE_HEADER) == 0)
    {
        return send_text(req, "403 Forbidden", "웹 설정 화면에서만 할 수 있습니다");
    }
    if ((target == NULL) || (req->content_len < FIRST_BYTES) || (req->content_len > target->size))
    {
        return send_text(req, "400 Bad Request", "파일 크기가 맞지 않습니다");
    }

    char* buffer = heap_caps_malloc(CHUNK_SIZE, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (buffer == NULL)
    {
        return send_text(req, "500 Internal Server Error", "메모리가 부족합니다");
    }

    ESP_LOGI(TAG, "Writing %u bytes to %s", (unsigned)req->content_len, target->label);
    const char* problem = write_firmware(req, target, buffer);
    heap_caps_free(buffer);

    if (problem != NULL)
    {
        ESP_LOGE(TAG, "Update failed, this firmware stays");
        return send_text(req, "400 Bad Request", problem);
    }

    ESP_LOGI(TAG, "Update complete");
    esp_err_t err = send_text(req, "200 OK", "ok");
    // saves the settings and restarts
    control_save_user_data(1);
    return err;
}

void firmware_update_register(httpd_handle_t server)
{
    static const httpd_uri_t Info = {.uri = "/update", .method = HTTP_GET, .handler = info_handler};
    static const httpd_uri_t Update = {.uri = "/update", .method = HTTP_POST, .handler = update_handler};

    ESP_ERROR_CHECK_WITHOUT_ABORT(httpd_register_uri_handler(server, &Info));
    ESP_ERROR_CHECK_WITHOUT_ABORT(httpd_register_uri_handler(server, &Update));
}

static void confirm(void* arg)
{
    esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Can't confirm this firmware: %s", esp_err_to_name(err));
    }
}

void firmware_update_confirm_later(void)
{
    const esp_timer_create_args_t args = {.callback = confirm, .name = "confirm"};
    esp_timer_handle_t timer;

    if ((esp_timer_create(&args, &timer) != ESP_OK) || (esp_timer_start_once(timer, CONFIRM_AFTER_US) != ESP_OK))
    {
        confirm(NULL);
    }
}
