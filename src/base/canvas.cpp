#include "canvas.h"
#include "platform.h"
#include "util.h"

struct Canvas {
  int16_t width;
  int16_t height;
  uint16_t *pixels;
  DisplayRef display;
};

CanvasRef canvas_init(CanvasOptions options) {
  GUARD_OPTIONS(options.width > 0 && options.height > 0, "Canvas size must be > 0");
  ALLOC_REF(CanvasRef, canvas);
  canvas->width = options.width;
  canvas->height = options.height;

  canvas->pixels = (uint16_t *)platform_alloc_large((size_t)options.width * options.height * sizeof(uint16_t));
  if (!canvas->pixels) {
    LOG_ERROR("Failed to allocate a %d x %d canvas", options.width, options.height);
    canvas_deinit(canvas);
    return NULL;
  }

  canvas->display = display_init(DisplayOptions{
      .width = options.width,
      .height = options.height,
      .pixels = canvas->pixels,
  });
  GUARD_INIT(canvas->display, canvas_deinit, canvas);

  return canvas;
}

DisplayRef canvas_get_display(CanvasRef canvas) {
  return canvas ? canvas->display : NULL;
}

void canvas_draw(CanvasRef canvas, DisplayRef display, Point origin) {
  if (!canvas) {
    return;
  }
  display_draw_bitmap(display, origin, canvas->pixels, canvas->width, canvas->height);
}

void canvas_deinit(CanvasRef canvas) {
  if (!canvas) {
    return;
  }
  display_deinit(canvas->display);
  free(canvas->pixels);
  free(canvas);
}
