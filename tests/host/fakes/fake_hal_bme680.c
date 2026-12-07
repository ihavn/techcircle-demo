#include "fake_hal_bme680.h"

#include <stddef.h>

#include "hal_bme680.h"

static esp_err_t s_init_result;
static esp_err_t s_read_result;
static float s_pressure_hpa;

void fake_hal_bme680_reset(void)
{
    s_init_result = ESP_OK;
    s_read_result = ESP_OK;
    s_pressure_hpa = 1000.0f;
}

void fake_hal_bme680_set_read_result(esp_err_t err, float pressure_hpa)
{
    s_read_result = err;
    s_pressure_hpa = pressure_hpa;
}

void fake_hal_bme680_set_init_result(esp_err_t err)
{
    s_init_result = err;
}

esp_err_t hal_bme680_init(void)
{
    return s_init_result;
}

esp_err_t hal_bme680_read_pressure(float *hpa)
{
    if (hpa == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_read_result != ESP_OK) {
        return s_read_result;
    }

    *hpa = s_pressure_hpa;
    return ESP_OK;
}
