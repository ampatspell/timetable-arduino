#include "placeholder.h"
#include "../app.h" // colours
#include "../base/util.h"

#define GAP 10 // px between the lines

struct Placeholder {
  FontRef font;      // not owned
  const char *title; // not owned
  const char *text;  // not owned
};

// Centred across the display.
static void prv_draw_line(PlaceholderRef placeholder, DisplayRef display, const char *text, int16_t y) {
  font_draw_text(placeholder->font, text,
                 FontTextOptions{
                     .display = display,
                     .x = (int16_t)((display->width() - font_get_text_width(placeholder->font, text)) / 2),
                     .y = y,
                     .color = TEXT_COLOR,
                     .background = BACKGROUND_COLOR,
                 });
}

PlaceholderRef placeholder_init(PlaceholderOptions options) {
  GUARD_OPTIONS(options.font && options.title && options.text, "Placeholder needs a font, a title and text");
  ALLOC_REF(PlaceholderRef, placeholder);
  placeholder->font = options.font;
  placeholder->title = options.title;
  placeholder->text = options.text;
  return placeholder;
}

void placeholder_draw(PlaceholderRef placeholder, DisplayRef display) {
  if (!placeholder || !display) {
    return;
  }
  int16_t line_height = font_get_height(placeholder->font);
  int16_t y = (display->height() - 2 * line_height - GAP) / 2;
  prv_draw_line(placeholder, display, placeholder->title, y);
  prv_draw_line(placeholder, display, placeholder->text, y + line_height + GAP);
}

void placeholder_deinit(PlaceholderRef placeholder) {
  if (!placeholder) {
    return;
  }
  free(placeholder);
}
