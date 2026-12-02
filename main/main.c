#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "techcircle_demo";

void app_main(void)
{
    ESP_LOGI(TAG, "TechCircle Copilot ESP32 demo ready.");

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        ESP_LOGI(TAG, "Heartbeat");
    }
}
