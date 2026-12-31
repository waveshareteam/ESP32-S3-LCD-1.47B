#include "I2C_Driver.h"
#include "esp_log.h"

static i2c_master_bus_handle_t bus;

void I2C_Init(void)
{
    const i2c_master_bus_config_t config = {
        .i2c_port = I2C_MASTER_NUM,
        .sda_io_num = I2C_Touch_SDA_IO,
        .scl_io_num = I2C_Touch_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&config, &bus));
    ESP_LOGI("I2C", "I2C initialized successfully");
}

esp_err_t I2C_AddDevice(uint8_t address, i2c_master_dev_handle_t *device)
{
    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };
    return i2c_master_bus_add_device(bus, &config, device);
}

esp_err_t I2C_Write(i2c_master_dev_handle_t device, uint8_t reg, const uint8_t *data, size_t length)
{
    i2c_master_transmit_multi_buffer_info_t buffers[] = {
        {.write_buffer = &reg, .buffer_size = 1},
        {.write_buffer = data, .buffer_size = length},
    };
    return i2c_master_multi_buffer_transmit(device, buffers, 2, I2C_MASTER_TIMEOUT_MS);
}

esp_err_t I2C_Read(i2c_master_dev_handle_t device, uint8_t reg, uint8_t *data, size_t length)
{
    return i2c_master_transmit_receive(device, &reg, 1, data, length, I2C_MASTER_TIMEOUT_MS);
}
