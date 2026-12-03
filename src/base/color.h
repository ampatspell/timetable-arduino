#pragma once

#include <Arduino.h>

// Mixes two RGB565 colours for a pixel that's partly covered: background at coverage 0, color at 255, in proportion
// between. For the smooth edges of text and icons.
uint16_t color_blend(uint16_t color, uint16_t background, uint8_t coverage);
