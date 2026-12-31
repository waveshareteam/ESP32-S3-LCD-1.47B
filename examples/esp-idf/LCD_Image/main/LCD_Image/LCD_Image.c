#include "LCD_Image.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "ST7789.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lodepng.h"

static const char *TAG = "Image";

// Compare numeric runs without converting them to a fixed-width integer.
static int compare_paths(const void *left, const void *right)
{
    const char *first = *(char *const *)left;
    const char *second = *(char *const *)right;
    const char *a = first;
    const char *b = second;
    for (;;) {
        // The supplied names mix "WaveshareImage1" and "Waveshare Image2".
        while (*a == ' ') ++a;
        while (*b == ' ') ++b;
        if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b)) {
            while (*a == '0') ++a;
            while (*b == '0') ++b;
            size_t na = strspn(a, "0123456789");
            size_t nb = strspn(b, "0123456789");
            if (na != nb) return na < nb ? -1 : 1;
            int diff = memcmp(a, b, na);
            if (diff) return diff;
            a += na;
            b += nb;
        } else {
            int diff = tolower((unsigned char)*a) - tolower((unsigned char)*b);
            if (diff) return diff;
            if (!*a) return strcmp(first, second);
            ++a;
            ++b;
        }
    }
}

static size_t scan_directory(const char *directory, char ***paths)
{
    DIR *dir = opendir(directory);
    if (!dir) {
        ESP_LOGE(TAG, "Cannot open %s: %s", directory, strerror(errno));
        return 0;
    }
    size_t count = 0;
    size_t capacity = 0;
    size_t dir_len = strlen(directory);
    const char *sep = dir_len && directory[dir_len - 1] == '/' ? "" : "/";
    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (!entry) {
            if (errno) ESP_LOGW(TAG, "Directory read failed: %s", strerror(errno));
            break;
        }
        const char *name = entry->d_name;
        const char *ext = strrchr(name, '.');
        if (entry->d_type != DT_REG || name[0] == '.' || !ext || strcasecmp(ext, ".png")) {
            continue;
        }
        if (count == capacity) {
            size_t next = capacity ? 2 * capacity : 16;
            char **list = realloc(*paths, next * sizeof(*list));
            if (!list) {
                ESP_LOGW(TAG, "Not enough memory to expand the playlist");
                break;
            }
            *paths = list;
            capacity = next;
        }
        size_t size = dir_len + strlen(name) + 2;
        char *path = malloc(size);
        if (!path) {
            ESP_LOGW(TAG, "Not enough memory for another path");
            break;
        }
        snprintf(path, size, "%s%s%s", directory, sep, name);
        (*paths)[count++] = path;
    }
    closedir(dir);
    if (count > 1) qsort(*paths, count, sizeof(**paths), compare_paths);
    ESP_LOGI(TAG, "Found %zu PNG files in %s", count, directory);
    return count;
}

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file) {
        ESP_LOGW(TAG, "%s: %s", path, strerror(errno));
        return NULL;
    }
    uint8_t *data = NULL;
    long length = fseek(file, 0, SEEK_END) == 0 ? ftell(file) : -1;
    if (length > 0 && fseek(file, 0, SEEK_SET) == 0) {
        *size = (size_t)length;
        data = heap_caps_malloc(*size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (data && fread(data, 1, *size, file) != *size) {
            heap_caps_free(data);
            data = NULL;
        }
    }
    fclose(file);
    if (!data) ESP_LOGW(TAG, "Cannot read %s into PSRAM (%ld bytes)", path, length);
    return data;
}

static void render_frame(uint16_t *frame, const uint8_t *rgba, unsigned width, unsigned height)
{
    unsigned w = width;
    unsigned h = height;
    if (width > LCD_WIDTH || height > LCD_HEIGHT) {
        if ((uint64_t)width * LCD_HEIGHT >= (uint64_t)height * LCD_WIDTH) {
            w = LCD_WIDTH;
            h = ((uint64_t)height * LCD_WIDTH + width / 2) / width;
            if (!h) h = 1;
        } else {
            h = LCD_HEIGHT;
            w = ((uint64_t)width * LCD_HEIGHT + height / 2) / height;
            if (!w) w = 1;
        }
    }
    const unsigned x0 = (LCD_WIDTH - w) / 2;
    const unsigned y0 = (LCD_HEIGHT - h) / 2;
    if (w != LCD_WIDTH || h != LCD_HEIGHT) {
        memset(frame, 0, LCD_WIDTH * LCD_HEIGHT * sizeof(*frame));
    }
    for (unsigned y = 0; y < h; ++y) {
        unsigned sy = (y * height + height / 2) / h;
        uint16_t *dst = frame + (y0 + y) * LCD_WIDTH + x0;
        for (unsigned x = 0; x < w; ++x) {
            unsigned sx = (x * width + width / 2) / w;
            const uint8_t *p = rgba + 4 * (sy * width + sx);
            // Composite straight alpha against black before quantizing to RGB565.
            unsigned r = (p[0] * p[3] + 127) / 255;
            unsigned g = (p[1] * p[3] + 127) / 255;
            unsigned b = (p[2] * p[3] + 127) / 255;
            dst[x] = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
        }
    }
}

static bool load_frame(const char *path, uint16_t *frame)
{
    size_t size = 0;
    uint8_t *data = read_file(path, &size);
    if (!data) return false;

    LodePNGState state;
    lodepng_state_init(&state);
    unsigned width = 0, height = 0;
    uint8_t *rgba = NULL;
    unsigned error = lodepng_inspect(&width, &height, &state, data, size);
    if (!error) {
        size_t available = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if ((uint64_t)width * height > available / 4) {
            ESP_LOGW(TAG, "Skipping %s (%ux%u): RGBA frame too large for PSRAM", path, width, height);
            lodepng_state_cleanup(&state);
            heap_caps_free(data);
            return false;
        }
        state.decoder.zlibsettings.max_output_size = available;
        error = lodepng_decode(&rgba, &width, &height, &state, data, size);
    }
    lodepng_state_cleanup(&state);
    heap_caps_free(data);
    if (error) {
        ESP_LOGW(TAG, "Skipping %s: %s", path, lodepng_error_text(error));
    } else {
        ESP_LOGI(TAG, "Displaying %s (%ux%u)", path, width, height);
        render_frame(frame, rgba, width, height);
    }
    heap_caps_free(rgba);
    return error == 0;
}

bool LCD_Image_Play(const char *directory, uint32_t interval_ms, uint16_t *frame)
{
    char **paths = NULL;
    size_t count = scan_directory(directory, &paths);
    TickType_t last_draw = 0;
    const TickType_t interval = pdMS_TO_TICKS(interval_ms);
    bool displayed = false;
    while (count) {
        size_t valid = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!load_frame(paths[i], frame)) {
                free(paths[i]);
                continue;
            }
            paths[valid++] = paths[i];
            // Decode the next frame while the panel is still showing the previous one.
            TickType_t elapsed = xTaskGetTickCount() - last_draw;
            if (displayed && elapsed < interval) vTaskDelay(interval - elapsed);
            last_draw = xTaskGetTickCount();
            LCD_DrawFrame(frame);
            displayed = true;
        }
        count = valid;
        if (count == 1) {
            // The controller retains the image without further SD reads or SPI writes.
            free(paths[0]);
            free(paths);
            return true;
        }
    }
    free(paths);
    return false;
}
