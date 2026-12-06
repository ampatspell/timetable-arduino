#pragma once

#include <Arduino.h>

// An RGB565 colour from 8-bit red, green and blue; the low bits are dropped.
#define COLOR_RGB(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))

// Mixes two RGB565 colours for a pixel that's partly covered: background at coverage 0, color at 255, in proportion
// between. For the smooth edges of text and icons.
uint16_t color_blend(uint16_t color, uint16_t background, uint8_t coverage);
