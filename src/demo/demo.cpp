#include "demo.h"
#include "../base/util.h"

#define TEXT "Hello World!"
#define FIRST_X 10           // px
#define FIRST_Y 10           // px
#define FIRST_MS 5000        // how long the first text stays alone
#define INTERVAL_MS 1000     // between the random ones
#define TEXT_SIZE_LIMIT 6    // random sizes are below this; the library takes 0 as 1
#define PIXEL_MARGIN_LIMIT 2 // random gaps between a text's pixels are below this

struct Demo {
  DisplayRef display; // not owned
  uint32_t drawn_ms;  // when the last text was drawn
  uint32_t wait_ms;   // from then until the next one
  bool is_dirty;      // has to be drawn
  bool has_drawn;     // the first text is fixed, the rest are random
};

static void prv_draw_first(DisplayRef display) {
  display->setCursor(FIRST_X, FIRST_Y);
  display->setTextColor(RGB565_RED);
  display->println(TEXT);
}

static void prv_draw_random(DisplayRef display) {
  display->setCursor(random(display->width()), random(display->height()));
  display->setTextColor(random(0xffff), random(0xffff));
  display->setTextSize(random(TEXT_SIZE_LIMIT), random(TEXT_SIZE_LIMIT), random(PIXEL_MARGIN_LIMIT));
  display->println(TEXT);
}

DemoRef demo_init(DemoOptions options) {
  GUARD_OPTIONS(options.display, "Demo needs a display");
  ALLOC_REF(DemoRef, demo);
  demo->display = options.display;
  demo->is_dirty = true;
  return demo;
}

void demo_update(DemoRef demo) {
  if (!demo || demo->is_dirty) {
    return;
  }
  if (millis() - demo->drawn_ms >= demo->wait_ms) {
    demo->is_dirty = true;
  }
}

void demo_draw(DemoRef demo) {
  if (!demo || !demo->is_dirty) {
    return;
  }
  demo->is_dirty = false;
  if (demo->has_drawn) {
    prv_draw_random(demo->display);
    demo->wait_ms = INTERVAL_MS;
  } else {
    prv_draw_first(demo->display);
    demo->wait_ms = FIRST_MS;
    demo->has_drawn = true;
  }
  demo->drawn_ms = millis();
}

void demo_deinit(DemoRef demo) {
  if (!demo) {
    return;
  }
  free(demo);
}
