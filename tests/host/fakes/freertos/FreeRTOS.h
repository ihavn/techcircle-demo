#pragma once

#include <stdint.h>

typedef uint32_t TickType_t;
#ifndef configTICK_RATE_HZ
#define configTICK_RATE_HZ 100U
#endif
#define pdMS_TO_TICKS(ms) ((ms) * configTICK_RATE_HZ / 1000U)
