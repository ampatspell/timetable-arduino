#include "color.h"

// One colour channel: from background at coverage 0 to color at 255, rounded.
static uint16_t prv_blend_channel(uint16_t color, uint16_t background, uint8_t coverage) {
  return (color * coverage + background * (255 - coverage) + 127) / 255;
}

// RGB565: 5 bits of red, 6 of green, 5 of blue.
uint16_t color_blend(uint16_t color, uint16_t background, uint8_t coverage) {
  uint16_t r = prv_blend_channel(color >> 11, background >> 11, coverage);
  uint16_t g = prv_blend_channel((color >> 5) & 0x3F, (background >> 5) & 0x3F, coverage);
  uint16_t b = prv_blend_channel(color & 0x1F, background & 0x1F, coverage);
  return (r << 11) | (g << 5) | b;
}
