#pragma once

#include <stdint.h>
#include "driver/i2c_master.h"


/********************* I2C *********************/
#define I2C_Touch_SCL_IO            47         /*!< GPIO number used for I2C master clock */
#define I2C_Touch_SDA_IO            48         /*!< GPIO number used for I2C master data  */
#define I2C_MASTER_NUM              0         /*!< I2C master i2c port number, the number of i2c peripheral interfaces available will depend on the chip */
#define I2C_MASTER_FREQ_HZ          400000    /*!< I2C master clock frequency */
#define I2C_MASTER_TIMEOUT_MS       1000


void I2C_Init(void);
esp_err_t I2C_AddDevice(uint8_t address, i2c_master_dev_handle_t *device);
// Reg addr is 8 bit
esp_err_t I2C_Write(i2c_master_dev_handle_t device, uint8_t reg, const uint8_t *data, size_t length);
esp_err_t I2C_Read(i2c_master_dev_handle_t device, uint8_t reg, uint8_t *data, size_t length);
