#include "screens.h"
#include "../base/canvas.h"
#include "../base/util.h"

#define SLIDE_DURATION_MS 300

struct Screens {
  DisplayRef display; // not owned
  uint16_t background;
  CanvasRef canvas;      // what's shown
  CanvasRef next_canvas; // what's sliding in; spare otherwise
  Screen screen;         // the one shown, or sliding in
  bool has_screen;
  bool is_dirty; // the panel doesn't show the canvas, or the slide's offset, yet
  bool is_sliding;
  ScreensDirection direction;
  uint32_t slide_start_ms;
  int16_t offset; // px, how far the slide has got: 0 to the display's width
};

static void prv_draw_screen(ScreensRef screens, CanvasRef canvas) {
  DisplayRef display = canvas_get_display(canvas);
  display_fill(display, screens->background);
  if (screens->screen.draw) {
    screens->screen.draw(display, screens->screen.context);
  }
}

// Starts and ends slowly.
static int16_t prv_get_offset(ScreensRef screens) {
  uint32_t elapsed_ms = millis() - screens->slide_start_ms;
  float t = MIN(elapsed_ms, SLIDE_DURATION_MS) / (float)SLIDE_DURATION_MS;
  return lroundf(t * t * (3 - 2 * t) * display_get_width(screens->display));
}

static void prv_draw_slide(ScreensRef screens) {
  int16_t width = display_get_width(screens->display);
  int16_t sign = screens->direction == SCREENS_DIRECTION_LEFT ? -1 : 1;
  int16_t x = sign * screens->offset;
  canvas_draw(screens->canvas, screens->display, Point{.x = x, .y = 0});
  canvas_draw(screens->next_canvas, screens->display, Point{.x = (int16_t)(x - sign * width), .y = 0});
}

static void prv_end_slide(ScreensRef screens) {
  CanvasRef canvas = screens->canvas;
  screens->canvas = screens->next_canvas;
  screens->next_canvas = canvas;
  screens->is_sliding = false;
}

ScreensRef screens_init(ScreensOptions options) {
  GUARD_OPTIONS(options.display, "Screens need a display");
  ALLOC_REF(ScreensRef, screens);
  screens->display = options.display;
  screens->background = options.background;

  CanvasOptions canvas_options = {
      .width = display_get_width(options.display),
      .height = display_get_height(options.display),
  };
  screens->canvas = canvas_init(canvas_options);
  GUARD_INIT(screens->canvas, screens_deinit, screens);

  screens->next_canvas = canvas_init(canvas_options);
  GUARD_INIT(screens->next_canvas, screens_deinit, screens);

  return screens;
}

bool screens_show(ScreensRef screens, Screen screen, ScreensDirection direction) {
  if (!screens || screens->is_sliding) {
    return false;
  }
  screens->screen = screen;
  if (!screens->has_screen) {
    screens->has_screen = true;
    prv_draw_screen(screens, screens->canvas);
    screens->is_dirty = true;
    return true;
  }
  prv_draw_screen(screens, screens->next_canvas);
  screens->direction = direction;
  screens->offset = 0;
  screens->is_sliding = true;
  screens->slide_start_ms = millis(); // after drawing, so the slide doesn't start with a jump
  return true;
}

void screens_tap(ScreensRef screens, Point point) {
  if (!screens || !screens->has_screen || screens->is_sliding) {
    return;
  }
  if (screens->screen.tap) {
    screens->screen.tap(point, screens->screen.context);
  }
}

void screens_update(ScreensRef screens) {
  if (!screens || !screens->has_screen) {
    return;
  }
  if (screens->is_sliding) {
    int16_t offset = prv_get_offset(screens);
    if (offset != screens->offset) {
      screens->offset = offset;
      screens->is_dirty = true;
    }
    return;
  }
  if (screens->screen.update && screens->screen.update(screens->screen.context)) {
    prv_draw_screen(screens, screens->canvas);
    screens->is_dirty = true;
  }
}

void screens_draw(ScreensRef screens) {
  if (!screens || !screens->is_dirty) {
    return;
  }
  screens->is_dirty = false;
  if (!screens->is_sliding) {
    canvas_draw(screens->canvas, screens->display, Point{.x = 0, .y = 0});
    return;
  }
  prv_draw_slide(screens);
  if (screens->offset >= display_get_width(screens->display)) {
    prv_end_slide(screens);
  }
}

void screens_deinit(ScreensRef screens) {
  if (!screens) {
    return;
  }
  canvas_deinit(screens->next_canvas);
  canvas_deinit(screens->canvas);
  free(screens);
}
