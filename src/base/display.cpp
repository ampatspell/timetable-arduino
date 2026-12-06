#include "display.h"
#include "util.h"

#define FILL_CHUNK 64 // px, of a row, for each call to a panel's handler in display_fill

struct Display {
  int16_t width;
  int16_t height;
  uint16_t *pixels; // not owned; NULL for a panel
  DisplayDrawHandler handler;
  void *context;
};

DisplayRef display_init(DisplayOptions options) {
  GUARD_OPTIONS(options.width > 0 && options.height > 0 && (options.pixels || options.handler),
                "Display needs a size, and pixels or a handler");
  ALLOC_REF(DisplayRef, display);
  display->width = options.width;
  display->height = options.height;
  display->pixels = options.pixels;
  display->handler = options.handler;
  display->context = options.context;
  return display;
}

int16_t display_get_width(DisplayRef display) {
  return display ? display->width : 0;
}

int16_t display_get_height(DisplayRef display) {
  return display ? display->height : 0;
}

static void prv_fill_panel(DisplayRef display, uint16_t color) {
  uint16_t chunk[FILL_CHUNK];
  for (int i = 0; i < FILL_CHUNK; i++) {
    chunk[i] = color;
  }
  for (int16_t y = 0; y < display->height; y++) {
    for (int16_t x = 0; x < display->width; x += FILL_CHUNK) {
      int16_t width = MIN(FILL_CHUNK, display->width - x);
      display->handler(Point{.x = x, .y = y}, chunk, width, 1, display->context);
    }
  }
}

void display_fill(DisplayRef display, uint16_t color) {
  if (!display) {
    return;
  }
  if (!display->pixels) {
    prv_fill_panel(display, color);
    return;
  }
  int32_t size = (int32_t)display->width * display->height;
  for (int32_t i = 0; i < size; i++) {
    display->pixels[i] = color;
  }
}

void display_draw_bitmap(DisplayRef display, Point origin, const uint16_t *pixels, int16_t width, int16_t height) {
  if (!display || !pixels) {
    return;
  }
  if (!display->pixels) {
    display->handler(origin, pixels, width, height, display->context);
    return;
  }
  // The part of the bitmap that's on the display.
  int16_t left = MAX(0, -origin.x);
  int16_t top = MAX(0, -origin.y);
  int16_t right = MIN(width, display->width - origin.x);
  int16_t bottom = MIN(height, display->height - origin.y);
  if (left >= right || top >= bottom) {
    return;
  }
  size_t row_size = (right - left) * sizeof(uint16_t);
  for (int16_t y = top; y < bottom; y++) {
    uint16_t *to = &display->pixels[(int32_t)(origin.y + y) * display->width + origin.x + left];
    memcpy(to, &pixels[(int32_t)y * width + left], row_size);
  }
}

void display_deinit(DisplayRef display) {
  if (!display) {
    return;
  }
  free(display);
}
