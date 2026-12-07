#pragma once

#include <stdint.h>
#include "esp_err.h"

typedef int gpio_num_t;

enum {
    GPIO_NUM_14 = 14,
    GPIO_NUM_25 = 25,
    GPIO_NUM_26 = 26,
    GPIO_NUM_27 = 27,
    GPIO_NUM_32 = 32,
    GPIO_MODE_OUTPUT = 1,
};

typedef struct {
    uint64_t pin_bit_mask;
    int mode;
} gpio_config_t;

esp_err_t gpio_set_level(gpio_num_t gpio_num, uint32_t level);
esp_err_t gpio_config(const gpio_config_t *config);
