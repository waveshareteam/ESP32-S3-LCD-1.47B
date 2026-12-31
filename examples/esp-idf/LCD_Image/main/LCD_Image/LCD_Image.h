#pragma once

#include <stdbool.h>
#include <stdint.h>

// Loops for multiple images. Returns true for one static image, false for none.
bool LCD_Image_Play(const char *directory, uint32_t interval_ms, uint16_t *frame);
