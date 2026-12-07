#pragma once

/* Host-test stub for ESP-IDF esp_log.h. Checks format strings, prints
 * nothing. */

#include <stdio.h>

#define ESP_LOG_STUB(tag, ...)         \
    do {                               \
        (void)(tag);                   \
        if (0) {                       \
            (void)printf(__VA_ARGS__); \
        }                              \
    } while (0)

#define ESP_LOGE(tag, ...) ESP_LOG_STUB(tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) ESP_LOG_STUB(tag, __VA_ARGS__)
#define ESP_LOGI(tag, ...) ESP_LOG_STUB(tag, __VA_ARGS__)
#define ESP_LOGD(tag, ...) ESP_LOG_STUB(tag, __VA_ARGS__)
#define ESP_LOGV(tag, ...) ESP_LOG_STUB(tag, __VA_ARGS__)
