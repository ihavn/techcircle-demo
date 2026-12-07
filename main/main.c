#include <stdint.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "barometer_app.h"
#include "hal_bme680.h"
#include "hal_stepper.h"

/* FR-02: fixed-rate sampling schedule, scheduled start to scheduled start. */
#define SAMPLING_PERIOD_MS        2000U
#define SAMPLING_TASK_STACK_BYTES 4096U
#define SAMPLING_TASK_PRIORITY    (tskIDLE_PRIORITY + 2U)

static const char *TAG = "techcircle_demo";

static StaticTask_t s_sampling_task_buffer;
static StackType_t s_sampling_task_stack[SAMPLING_TASK_STACK_BYTES / sizeof(StackType_t)];

static void barometer_sampling_task(void *arg)
{
    (void)arg;

    const TickType_t period = pdMS_TO_TICKS(SAMPLING_PERIOD_MS);
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        (void)barometer_app_process_sample(); /* errors are logged inside */

        /* FR-02: when an operation overruns its interval, skip the missed
         * scheduled samples instead of issuing back-to-back catch-up reads.
         * Each non-blocking return advances one already-passed interval. */
        uint32_t skipped = 0U;
        while (xTaskDelayUntil(&last_wake, period) == pdFALSE) {
            ++skipped;
        }

        if (skipped > 0U) {
            ESP_LOGW(TAG, "Sampling overran; skipped %u interval(s)", (unsigned int)skipped);
        }
    }
}

void app_main(void)
{
    esp_err_t err = hal_bme680_init();
    if (err != ESP_OK) {
        /* ER-01: without a working sensor, do not start normal sampling. */
        ESP_LOGE(TAG, "Sensor initialization failed (err %d); sampling not started", (int)err);
        return;
    }

    barometer_app_reset();

    err = hal_stepper_init();
    if (err != ESP_OK) {
        /* ER-02: the position stays unknown and needle movement inhibited. */
        ESP_LOGE(TAG, "Stepper init failed (err %d); needle movement inhibited", (int)err);
    } else {
        err = barometer_app_home();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Homing failed (err %d); needle movement inhibited", (int)err);
        }
    }

    TaskHandle_t task = xTaskCreateStatic(barometer_sampling_task, "baro_sample",
                                          sizeof(s_sampling_task_stack) / sizeof(StackType_t),
                                          NULL, SAMPLING_TASK_PRIORITY, s_sampling_task_stack,
                                          &s_sampling_task_buffer);
    if (task == NULL) {
        ESP_LOGE(TAG, "Failed to create the sampling task");
        return;
    }

    ESP_LOGI(TAG, "Barometer sampling started (every %u ms)", (unsigned int)SAMPLING_PERIOD_MS);
}
