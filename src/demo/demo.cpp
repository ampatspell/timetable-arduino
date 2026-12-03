#include "demo.h"
#include "../base/util.h"

#define TEXT_SIZE 4    // 24 x 32 px a digit: the longest number (10 digits) just fits across the display
#define TEXT_HEIGHT 32 // px

struct Demo {
  DisplayRef display; // not owned
  uint32_t number;
};

DemoRef demo_init(DemoOptions options) {
  GUARD_OPTIONS(options.display, "Demo needs a display");
  ALLOC_REF(DemoRef, demo);
  demo->display = options.display;
  return demo;
}

void demo_update(DemoRef demo) {
  if (!demo) {
    return;
  }
  demo->number++;
}

// No is_dirty: the number changes on every update.
void demo_draw(DemoRef demo) {
  if (!demo) {
    return;
  }
  DisplayRef display = demo->display;
  display->setTextSize(TEXT_SIZE);
  display->setTextColor(RGB565_WHITE, RGB565_BLACK); // the background covers the previous number, without a flicker
  display->setCursor(0, (display->height() - TEXT_HEIGHT) / 2);
  display->print(demo->number);
}

void demo_deinit(DemoRef demo) {
  if (!demo) {
    return;
  }
  free(demo);
}
