#include "driver/i2c_master.h"
#include "freertos/task.h"
#include "unity.h"

struct fake_i2c_bus { int unused; };
struct fake_i2c_device { int unused; };

static struct fake_i2c_bus bus;
static struct fake_i2c_device device;
static esp_err_t add_result;
static esp_err_t remove_result;
static esp_err_t delete_result;
static unsigned int bus_creations;
static unsigned int bus_deletions;
static unsigned int device_removals;

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *config,
                             i2c_master_bus_handle_t *out)
{
    (void)config;
    ++bus_creations;
    *out = &bus;
    return ESP_OK;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t handle,
                                    const i2c_device_config_t *config,
                                    i2c_master_dev_handle_t *out)
{
    (void)handle;
    (void)config;
    if (add_result == ESP_OK) {
        *out = &device;
    }
    return add_result;
}

esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t handle)
{
    TEST_ASSERT_EQUAL_PTR(&device, handle);
    ++device_removals;
    return remove_result;
}

esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t handle)
{
    TEST_ASSERT_EQUAL_PTR(&bus, handle);
    ++bus_deletions;
    return delete_result;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t handle, const uint8_t *buffer,
                              size_t length, int timeout_ms)
{
    (void)handle;
    (void)buffer;
    (void)length;
    (void)timeout_ms;
    return ESP_FAIL;
}

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t handle,
                                      const uint8_t *write_buffer, size_t write_length,
                                      uint8_t *read_buffer, size_t read_length, int timeout_ms)
{
    (void)handle;
    (void)write_buffer;
    (void)write_length;
    (void)read_buffer;
    (void)read_length;
    (void)timeout_ms;
    return ESP_FAIL;
}

void vTaskDelay(TickType_t ticks) { (void)ticks; }
void esp_rom_delay_us(uint32_t us) { (void)us; }
static const char *esp_err_to_name(esp_err_t err) { (void)err; return "test error"; }

#include "../../components/hal_drivers/hal_bme680.c"

void setUp(void)
{
    add_result = ESP_OK;
    remove_result = ESP_OK;
    delete_result = ESP_OK;
    bus_creations = 0U;
    bus_deletions = 0U;
    device_removals = 0U;
}

void tearDown(void) {}

void test_failed_bus_deletion_is_retried_before_creating_another_bus(void)
{
    add_result = ESP_ERR_TIMEOUT;
    delete_result = ESP_FAIL;
    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, hal_bme680_init());
    TEST_ASSERT_EQUAL_UINT(1, bus_creations);
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_bme680_init());
    TEST_ASSERT_EQUAL_UINT(1, bus_creations);
    TEST_ASSERT_EQUAL_UINT(2, bus_deletions);

    delete_result = ESP_OK;
    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, hal_bme680_init());
    TEST_ASSERT_EQUAL_UINT(2, bus_creations);
    TEST_ASSERT_EQUAL_UINT(4, bus_deletions);
}

void test_failed_device_removal_is_retried_before_deleting_bus(void)
{
    remove_result = ESP_FAIL;
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_bme680_init());
    TEST_ASSERT_EQUAL_UINT(1, device_removals);
    TEST_ASSERT_EQUAL_UINT(0, bus_deletions);
    TEST_ASSERT_EQUAL(ESP_FAIL, hal_bme680_init());
    TEST_ASSERT_EQUAL_UINT(1, bus_creations);
    TEST_ASSERT_EQUAL_UINT(2, device_removals);
    TEST_ASSERT_EQUAL_UINT(0, bus_deletions);

    remove_result = ESP_OK;
    add_result = ESP_ERR_TIMEOUT;
    TEST_ASSERT_EQUAL(ESP_ERR_TIMEOUT, hal_bme680_init());
    TEST_ASSERT_EQUAL_UINT(2, bus_creations);
    TEST_ASSERT_EQUAL_UINT(3, device_removals);
    TEST_ASSERT_EQUAL_UINT(2, bus_deletions);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_failed_bus_deletion_is_retried_before_creating_another_bus);
    RUN_TEST(test_failed_device_removal_is_retried_before_deleting_bus);
    return UNITY_END();
}
