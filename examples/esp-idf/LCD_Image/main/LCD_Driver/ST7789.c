#include "ST7789.h"

#include <string.h>
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_st7789.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define LCD_HOST       SPI3_HOST
#define LCD_SCLK       40
#define LCD_MOSI       45
#define LCD_CS         42
#define LCD_DC         41
#define LCD_RST        39
#define LCD_BL         46
#define LCD_OFFSET_X   34
#define LCD_OFFSET_Y   0
#define DMA_LINES      16

static esp_lcd_panel_handle_t panel;
static SemaphoreHandle_t transfer_done;
static DMA_ATTR uint16_t dma_buffer[LCD_WIDTH * DMA_LINES];

static bool IRAM_ATTR on_transfer_done(esp_lcd_panel_io_handle_t io,
                                      esp_lcd_panel_io_event_data_t *event, void *ctx)
{
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)ctx, &wake);
    return wake == pdTRUE;
}

static void init_backlight(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = 4000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    const ledc_channel_config_t channel = {
        .gpio_num = LCD_BL,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void LCD_SetBacklight(unsigned percent)
{
    if (percent > 100) {
        percent = 100;
    }
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0,
                                  (1023 * percent + 50) / 100));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

static void init_st7789t(esp_lcd_panel_io_handle_t io)
{
    // Board-specific RAM control, porch, voltages and gamma from the 1.47B Test panel.
    static const struct {
        uint8_t cmd;
        uint8_t len;
        uint8_t data[14];
    } params[] = {
        {0xB0, 2, {0x00, 0xE8}}, // Little-endian RGB565
        {0xB2, 5, {0x0C, 0x0C, 0x00, 0x33, 0x33}},
        {0xB7, 1, {0x75}},
        {0xBB, 1, {0x1A}},
        {0xC0, 1, {0x80}},
        {0xC2, 2, {0x01, 0xFF}},
        {0xC3, 1, {0x13}},
        {0xC4, 1, {0x20}},
        {0xC6, 1, {0x0F}},
        {0xD0, 2, {0xA4, 0xA1}},
        {0xE0, 14, {0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38, 0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30}},
        {0xE1, 14, {0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37, 0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x2E}},
    };
    for (size_t i = 0; i < sizeof(params) / sizeof(params[0]); ++i) {
        ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(io, params[i].cmd, params[i].data, params[i].len));
    }
}

void LCD_Init(void)
{
    init_backlight();
    transfer_done = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(transfer_done ? ESP_OK : ESP_ERR_NO_MEM);
    const spi_bus_config_t bus = {
        .sclk_io_num = LCD_SCLK,
        .mosi_io_num = LCD_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = sizeof(dma_buffer),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO));
    esp_lcd_panel_io_handle_t io;
    const esp_lcd_panel_io_spi_config_t spi = {
        .cs_gpio_num = LCD_CS,
        .dc_gpio_num = LCD_DC,
        .spi_mode = 0,
        .pclk_hz = 12000000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .trans_queue_depth = 1,
        .on_color_trans_done = on_transfer_done,
        .user_ctx = transfer_done,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(LCD_HOST, &spi, &io));
    const esp_lcd_panel_dev_config_t config = {
        .reset_gpio_num = LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .data_endian = LCD_RGB_DATA_ENDIAN_LITTLE,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &config, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    init_st7789t(io);
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, true, false));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, LCD_OFFSET_X, LCD_OFFSET_Y));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));
}

void LCD_DrawFrame(const uint16_t *frame)
{
    for (int y = 0; y < LCD_HEIGHT; y += DMA_LINES) {
        int lines = LCD_HEIGHT - y < DMA_LINES ? LCD_HEIGHT - y : DMA_LINES;
        memcpy(dma_buffer, frame + y * LCD_WIDTH, lines * LCD_WIDTH * sizeof(*frame));
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel, 0, y, LCD_WIDTH, y + lines, dma_buffer));
        // draw_bitmap queues DMA; do not overwrite the buffer before the final SPI interrupt.
        xSemaphoreTake(transfer_done, portMAX_DELAY);
    }
}
