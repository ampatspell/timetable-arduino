#include "demo.h"
#include "../app.h" // colours
#include "../base/util.h"

#define TITLE_TEXT "Čau, Maija saule! ❤"
#define GAP 10              // px between the icon, the title and the number
#define TEXT_BUFFER_SIZE 11 // the longest number, 10 digits, and the end of the string

struct Demo {
  DisplayRef display; // not owned
  FontRef font;       // not owned
  IconsRef icons;     // not owned
  uint32_t number;
  bool has_drawn_header; // the icon and the title never change, so they're drawn only once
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

// The icon and the title, above y.
static void prv_draw_header(DemoRef demo, int16_t y) {
  int16_t title_y = y - GAP - font_get_height(demo->font);
  prv_draw_text(demo, TITLE_TEXT, title_y);
  icons_draw(demo->icons, ICON_ID_SUN,
             IconsDrawOptions{
                 .x = (int16_t)((demo->display->width() - icons_get_width(demo->icons)) / 2),
                 .y = (int16_t)(title_y - GAP - icons_get_height(demo->icons)),
                 .color = TEXT_COLOR,
                 .background = BACKGROUND_COLOR,
             });
}

DemoRef demo_init(DemoOptions options) {
  GUARD_OPTIONS(options.display && options.font && options.icons, "Demo needs a display, a font and icons");
  ALLOC_REF(DemoRef, demo);
  demo->display = options.display;
  demo->font = options.font;
  demo->icons = options.icons;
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
  int16_t number_y = (demo->display->height() - font_get_height(demo->font)) / 2;
  if (!demo->has_drawn_header) {
    prv_draw_header(demo, number_y);
    demo->has_drawn_header = true;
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
