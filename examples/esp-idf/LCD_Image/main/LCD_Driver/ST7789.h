#pragma once

#include <stdint.h>

#define LCD_WIDTH   172
#define LCD_HEIGHT  320

void LCD_Init(void);
void LCD_SetBacklight(unsigned percent);
// Synchronous full-frame write, native little-endian RGB565.
void LCD_DrawFrame(const uint16_t *frame);
