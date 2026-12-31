idf_component_register(
                         SRCS "main.c"
                              "LCD_Driver/Vernon_ST7789T/Vernon_ST7789T.c"
                              "LCD_Driver/ST7789.c"
                              "LVGL_Driver/LVGL_Driver.c"
                              "LVGL_UI/LVGL_Example.c"
                              "SD_Card/SD_MMC.c"
                              "RGB/RGB.c"
                              "Wireless/Wireless.c"
                              "Button_Driver/multi_button.c"
                              "Button_Driver/Button_Driver.c"
                              "Simulated_Gesture/Simulated_Gesture.c"
                              "BAT_Driver/BAT_Driver.c"
                              "I2C_Driver/I2C_Driver.c"
                              "QMI8658/QMI8658.c"

                         PRIV_REQUIRES
                              bt esp_event esp_netif esp_wifi nvs_flash
                              esp_adc esp_lcd esp_timer fatfs sdmmc spi_flash
                              esp_driver_gpio esp_driver_i2c esp_driver_ledc
                              esp_driver_sdmmc esp_driver_spi
                              espressif__led_strip lvgl__lvgl

                         INCLUDE_DIRS
                              "./LCD_Driver/Vernon_ST7789T"
                              "./LCD_Driver"
                              "./LVGL_Driver"
                              "./LVGL_UI"
                              "./SD_Card"
                              "./RGB"
                              "./Wireless"
                              "./I2C_Driver"
                              "./QMI8658"
                              "./BAT_Driver"
                              "./Button_Driver"
                              "./Simulated_Gesture"
                              "."
                       )
