idf_component_register(
    SRCS "main.c" "LCD_Driver/ST7789.c" "SD_Card/SD_MMC.c" "LCD_Image/LCD_Image.c"
    INCLUDE_DIRS "LCD_Driver" "SD_Card" "LCD_Image"
    PRIV_REQUIRES esp_lcd esp_driver_spi esp_driver_ledc esp_driver_gpio
                  esp_driver_sdmmc sdmmc fatfs esp_psram png_decoder
)
