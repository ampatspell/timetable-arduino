#pragma once

#include "point.h"
#include <stdint.h>

typedef struct Display *DisplayRef; // opaque: struct is only defined in display.cpp

// Draws a bitmap on a panel, see DisplayOptions.
typedef void (*DisplayDrawHandler)(Point origin, const uint16_t *pixels, int16_t width, int16_t height, void *context);

typedef struct {
  int16_t width;  // px, > 0
  int16_t height; // px, > 0
  // width * height RGB565 pixels, row by row from the top left, to draw into; not owned, must outlive the display. NULL
  // for a panel that's drawn on with the handler.
  uint16_t *pixels;
  // Without pixels: draws a bitmap of width * height RGB565 pixels with its top left corner at origin, and cuts off
  // what's outside the panel. Ignored with pixels.
  DisplayDrawHandler handler;
  void *context; // passed to the handler
} DisplayOptions;

// Something to draw on, the same way on every platform: a buffer of pixels, like a canvas's (canvas.h), or a panel that
// the platform's base draws on with a handler (base.h). Returns NULL if the size isn't > 0, without pixels or a
// handler, or if allocation fails. Owned by the module that creates it.
DisplayRef display_init(DisplayOptions options);

// In px. 0 for NULL.
int16_t display_get_width(DisplayRef display);
int16_t display_get_height(DisplayRef display);

// Fills the whole display with an RGB565 colour. On a panel it takes a call to the handler for every 64 px. No-op for
// NULL.
void display_fill(DisplayRef display, uint16_t color);

// Draws width * height RGB565 pixels, row by row from the top left, with their top left corner at origin; what's
// outside the display is cut off. No-op for a NULL display or pixels.
void display_draw_bitmap(DisplayRef display, Point origin, const uint16_t *pixels, int16_t width, int16_t height);

// Doesn't free the pixels.
void display_deinit(DisplayRef display);
