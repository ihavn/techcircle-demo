#include "hal_bme680.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "bme68x.h"

/* Pin mapping and bus parameters live only inside the HAL. */
#define HAL_BME680_I2C_PORT       I2C_NUM_0
#define HAL_BME680_I2C_SDA_GPIO   21
#define HAL_BME680_I2C_SCL_GPIO   22
#define HAL_BME680_I2C_FREQ_HZ    100000U
#define HAL_BME680_I2C_ADDR       BME68X_I2C_ADDR_LOW /* 0x76 */
#define HAL_BME680_I2C_TIMEOUT_MS 100

/* Largest Bosch API burst write is BME68X_LEN_INTERLEAVE_BUFF (20) bytes. */
#define HAL_BME680_WRITE_BUF_LEN  (BME68X_LEN_INTERLEAVE_BUFF + 1U)

static const char *TAG = "hal_bme680";

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;
static struct bme68x_dev s_bme;
static struct bme68x_conf s_conf;
static bool s_initialized;

static BME68X_INTF_RET_TYPE hal_bme680_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t length,
                                                void *intf_ptr)
{
    (void)intf_ptr;

    esp_err_t err = i2c_master_transmit_receive(s_dev, &reg_addr, 1U, reg_data, length,
                                                HAL_BME680_I2C_TIMEOUT_MS);

    return (err == ESP_OK) ? BME68X_INTF_RET_SUCCESS : BME68X_E_COM_FAIL;
}

static BME68X_INTF_RET_TYPE hal_bme680_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t length,
                                                 void *intf_ptr)
{
    static uint8_t buf[HAL_BME680_WRITE_BUF_LEN];

    (void)intf_ptr;

    if (length > (uint32_t)(sizeof(buf) - 1U)) {
        return BME68X_E_COM_FAIL;
    }

    buf[0] = reg_addr;
    memcpy(&buf[1], reg_data, length);

    esp_err_t err = i2c_master_transmit(s_dev, buf, length + 1U, HAL_BME680_I2C_TIMEOUT_MS);

    return (err == ESP_OK) ? BME68X_INTF_RET_SUCCESS : BME68X_E_COM_FAIL;
}

static void hal_bme680_delay_us(uint32_t period_us, void *intf_ptr)
{
    (void)intf_ptr;

    if (period_us >= 1000U) {
        /* One extra tick guarantees at least the requested delay. */
        vTaskDelay(pdMS_TO_TICKS((period_us + 999U) / 1000U) + 1U);
    } else {
        esp_rom_delay_us(period_us);
    }
}

static esp_err_t hal_bme680_release_bus(void)
{
    if (s_dev != NULL) {
        esp_err_t err = i2c_master_bus_rm_device(s_dev);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to remove I2C device (err %d)", (int)err);
            return err;
        }
        s_dev = NULL;
    }

    if (s_bus != NULL) {
        esp_err_t err = i2c_del_master_bus(s_bus);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Failed to delete I2C bus (err %d)", (int)err);
            return err;
        }
        s_bus = NULL;
    }
    return ESP_OK;
}

esp_err_t hal_bme680_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    esp_err_t err = hal_bme680_release_bus();
    if (err != ESP_OK) {
        return err;
    }

    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = HAL_BME680_I2C_PORT,
        .sda_io_num = HAL_BME680_I2C_SDA_GPIO,
        .scl_io_num = HAL_BME680_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        /* The board provides 4.7 kohm pull-ups on SDA/SCL. */
        .flags.enable_internal_pullup = false,
    };

    err = i2c_new_master_bus(&bus_cfg, &s_bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus setup failed: %s", esp_err_to_name(err));
        return err;
    }

    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = HAL_BME680_I2C_ADDR,
        .scl_speed_hz = HAL_BME680_I2C_FREQ_HZ,
    };

    err = i2c_master_bus_add_device(s_bus, &dev_cfg, &s_dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C device setup failed: %s", esp_err_to_name(err));
        hal_bme680_release_bus();
        return err;
    }

    s_bme.intf = BME68X_I2C_INTF;
    s_bme.intf_ptr = NULL;
    s_bme.read = hal_bme680_i2c_read;
    s_bme.write = hal_bme680_i2c_write;
    s_bme.delay_us = hal_bme680_delay_us;
    s_bme.amb_temp = 25;

    int8_t rslt = bme68x_init(&s_bme);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Sensor init failed (bme68x rslt %d)", (int)rslt);
        hal_bme680_release_bus();
        return (rslt == BME68X_E_DEV_NOT_FOUND) ? ESP_ERR_NOT_FOUND : ESP_FAIL;
    }

    /* Project measurement configuration (see project specification §4):
     * forced mode, T x1, P x1, humidity skipped, IIR filter off, gas off. */
    s_conf.os_hum = BME68X_OS_NONE;
    s_conf.os_temp = BME68X_OS_1X;
    s_conf.os_pres = BME68X_OS_1X;
    s_conf.filter = BME68X_FILTER_OFF;
    s_conf.odr = BME68X_ODR_NONE;

    rslt = bme68x_set_conf(&s_conf, &s_bme);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Sensor measurement config failed (bme68x rslt %d)", (int)rslt);
        hal_bme680_release_bus();
        return ESP_FAIL;
    }

    const struct bme68x_heatr_conf heatr_cfg = {
        .enable = BME68X_DISABLE,
    };

    rslt = bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heatr_cfg, &s_bme);
    if (rslt != BME68X_OK) {
        ESP_LOGE(TAG, "Gas heater disable failed (bme68x rslt %d)", (int)rslt);
        hal_bme680_release_bus();
        return ESP_FAIL;
    }

    s_initialized = true;
    ESP_LOGI(TAG, "BME680 initialized (I2C0, addr 0x%02X, 100 kHz)", (unsigned int)HAL_BME680_I2C_ADDR);

    return ESP_OK;
}

esp_err_t hal_bme680_read_pressure(float *hpa)
{
    if (hpa == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (!s_initialized) {
        ESP_LOGE(TAG, "Pressure read before successful initialization");
        return ESP_ERR_INVALID_STATE;
    }

    int8_t rslt = bme68x_set_op_mode(BME68X_FORCED_MODE, &s_bme);
    if (rslt != BME68X_OK) {
        ESP_LOGW(TAG, "Forced-mode trigger failed (bme68x rslt %d)", (int)rslt);
        return ESP_FAIL;
    }

    uint32_t meas_dur_us = bme68x_get_meas_dur(BME68X_FORCED_MODE, &s_conf, &s_bme);
    hal_bme680_delay_us(meas_dur_us, NULL);

    struct bme68x_data data;
    uint8_t n_fields = 0U;

    rslt = bme68x_get_data(BME68X_FORCED_MODE, &data, &n_fields, &s_bme);
    if (rslt != BME68X_OK || n_fields == 0U) {
        ESP_LOGW(TAG, "Pressure readout failed (bme68x rslt %d, fields %u)", (int)rslt,
                 (unsigned int)n_fields);
        return (rslt < 0) ? ESP_FAIL : ESP_ERR_INVALID_RESPONSE;
    }

    /* Bosch API reports pressure in Pa; the application works in hPa. */
    *hpa = data.pressure / 100.0f;

    return ESP_OK;
}
