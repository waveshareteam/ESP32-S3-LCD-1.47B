#pragma once

#include "esp_err.h"

#define SD_MOUNT_POINT "/sdcard"

esp_err_t SD_Init(void);
