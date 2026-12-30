#include "LCD_Image.h"
#include "SD_MMC.h"
#include "ST7789.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define IMAGE_DIRECTORY    SD_MOUNT_POINT
#define IMAGE_INTERVAL_MS  2000
#define LCD_BACKLIGHT      90

void app_main(void)
{
    LCD_Init();
    uint16_t *frame = heap_caps_calloc(LCD_WIDTH * LCD_HEIGHT, sizeof(*frame),
                                      MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    ESP_ERROR_CHECK(frame ? ESP_OK : ESP_ERR_NO_MEM);
    LCD_DrawFrame(frame);
    LCD_SetBacklight(LCD_BACKLIGHT);

    esp_err_t err;
    while ((err = SD_Init()) != ESP_OK) {
        ESP_LOGW("SD", "Mount failed (%s), retrying in 3 s", esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
    while (!LCD_Image_Play(IMAGE_DIRECTORY, IMAGE_INTERVAL_MS, frame)) {
        ESP_LOGW("Image", "No playable PNG in %s, retrying in 5 s", IMAGE_DIRECTORY);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
    heap_caps_free(frame);
}
