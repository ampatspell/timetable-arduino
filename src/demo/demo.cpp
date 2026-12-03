#include "demo.h"
#include "../app.h" // colours
#include "../base/util.h"

#define TITLE_TEXT "Čau, Maija saule!"
#define TITLE_GAP 10        // px between the title and the number
#define TEXT_BUFFER_SIZE 11 // the longest number, 10 digits, and the end of the string

struct Demo {
  DisplayRef display; // not owned
  FontRef font;       // not owned
  uint32_t number;
  bool has_drawn_title; // it never changes, so it's drawn only once
};

// Centred across the display.
static void prv_draw_text(DemoRef demo, const char *text, int16_t y) {
  font_draw_text(demo->font, text,
                 FontTextOptions{
                     .x = (int16_t)((demo->display->width() - font_get_text_width(demo->font, text)) / 2),
                     .y = y,
                     .color = TEXT_COLOR,
                     .background = BACKGROUND_COLOR,
                 });
}

DemoRef demo_init(DemoOptions options) {
  GUARD_OPTIONS(options.display && options.font, "Demo needs a display and a font");
  ALLOC_REF(DemoRef, demo);
  demo->display = options.display;
  demo->font = options.font;
  return demo;
}

void demo_update(DemoRef demo) {
  if (!demo) {
    return;
  }
  demo->number++;
}

// No is_dirty for the number: it changes on every update.
void demo_draw(DemoRef demo) {
  if (!demo) {
    return;
  }
  int16_t height = font_get_height(demo->font);
  int16_t number_y = (demo->display->height() - height) / 2;
  if (!demo->has_drawn_title) {
    prv_draw_text(demo, TITLE_TEXT, number_y - TITLE_GAP - height);
    demo->has_drawn_title = true;
  }
  char text[TEXT_BUFFER_SIZE];
  snprintf(text, sizeof(text), "%lu", (unsigned long)demo->number);
  prv_draw_text(demo, text, number_y);
}

void demo_deinit(DemoRef demo) {
  if (!demo) {
    return;
  }
  free(demo);
}
