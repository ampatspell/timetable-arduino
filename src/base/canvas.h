#pragma once

#include "display.h"
#include "point.h"

typedef struct Canvas *CanvasRef; // opaque: struct is only defined in canvas.cpp

typedef struct {
  int16_t width;  // px, > 0
  int16_t height; // px, > 0
} CanvasOptions;

// An off-screen buffer to draw on like on the panel. It takes width * height * 2 bytes, in PSRAM on the board
// (platform_alloc_large, platform.h): the PSRAM board option has to be on. Its pixels are undefined until they're
// drawn. Returns NULL if a size isn't > 0 or allocation fails. Owned by the module that creates it.
CanvasRef canvas_init(CanvasOptions options);

// Draws on the canvas. Owned by the canvas. NULL for NULL.
DisplayRef canvas_get_display(CanvasRef canvas);

// Draws the whole canvas on a display, with its top left corner at origin; what's outside the display is cut off. No-op
// for a NULL canvas or display.
void canvas_draw(CanvasRef canvas, DisplayRef display, Point origin);

void canvas_deinit(CanvasRef canvas);
