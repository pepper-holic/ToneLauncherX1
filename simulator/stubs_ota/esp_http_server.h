#pragma once
#include <stddef.h>
#include "esp_err.h"
#define HTTPD_SOCK_ERR_TIMEOUT -3
#define HTTPD_SOCK_ERR_FAIL -1
#ifndef ESP_ERROR_CHECK_WITHOUT_ABORT
#define ESP_ERROR_CHECK_WITHOUT_ABORT(x) (x)
#endif
typedef void* httpd_handle_t;
typedef enum { HTTP_GET, HTTP_POST } httpd_method_t;
typedef struct { size_t content_len; } httpd_req_t;
typedef struct { const char* uri; httpd_method_t method; esp_err_t (*handler)(httpd_req_t*); void* user_ctx; } httpd_uri_t;
esp_err_t httpd_register_uri_handler(httpd_handle_t server, const httpd_uri_t* uri);
esp_err_t httpd_resp_set_status(httpd_req_t* req, const char* status);
esp_err_t httpd_resp_set_type(httpd_req_t* req, const char* type);
esp_err_t httpd_resp_set_hdr(httpd_req_t* req, const char* name, const char* value);
esp_err_t httpd_resp_sendstr(httpd_req_t* req, const char* text);
int httpd_req_recv(httpd_req_t* req, char* buffer, size_t length);
size_t httpd_req_get_hdr_value_len(httpd_req_t* req, const char* name);
