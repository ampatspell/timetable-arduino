#include "message_screen.h"
#include "../app.h" // colours
#include "../base/util.h"

#define TEXT_BUFFER_SIZE 128 // bytes, with the end of the string
#define LINE_GAP 6           // px between the lines
#define ICON_GAP 10          // px between the icon and the first line

struct MessageScreen {
  FontRef font;   // not owned
  IconsRef icons; // not owned
  IconId icon;    // ICON_ID_COUNT: none
  char text[TEXT_BUFFER_SIZE];
  bool is_dirty;
};

static int prv_get_line_count(const char *text) {
  int count = 1;
  while ((text = strchr(text, '\n'))) {
    text++;
    count++;
  }
  return count;
}

// Centred across the display.
static void prv_draw_line(MessageScreenRef screen, DisplayRef display, const char *line, int16_t y) {
  font_draw_text(screen->font, line,
                 FontTextOptions{
                     .display = display,
                     .x = (int16_t)((display->width() - font_get_text_width(screen->font, line)) / 2),
                     .y = y,
                     .color = TEXT_COLOR,
                     .background = BACKGROUND_COLOR,
                 });
}

// Centred across the display.
static void prv_draw_icon(MessageScreenRef screen, DisplayRef display, int16_t y) {
  icons_draw(screen->icons, screen->icon,
             IconsDrawOptions{
                 .display = display,
                 .x = (int16_t)((display->width() - icons_get_width(screen->icons)) / 2),
                 .y = y,
                 .color = TEXT_COLOR,
                 .background = BACKGROUND_COLOR,
             });
}

MessageScreenRef message_screen_init(MessageScreenOptions options) {
  GUARD_OPTIONS(options.font && options.icons, "Message screen needs a font and icons");
  ALLOC_REF(MessageScreenRef, screen);
  screen->font = options.font;
  screen->icons = options.icons;
  screen->icon = options.icon;
  message_screen_set_text(screen, options.text);
  return screen;
}

void message_screen_set_text(MessageScreenRef screen, const char *text) {
  if (!screen) {
    return;
  }
  char copy[TEXT_BUFFER_SIZE]; // cut off like the current one, to compare them
  strlcpy(copy, text ? text : "", sizeof(copy));
  if (strcmp(copy, screen->text) == 0) {
    return;
  }
  strlcpy(screen->text, copy, sizeof(screen->text));
  screen->is_dirty = true;
}

void message_screen_set_icon(MessageScreenRef screen, IconId icon) {
  if (!screen || screen->icon == icon) {
    return;
  }
  screen->icon = icon;
  screen->is_dirty = true;
}

bool message_screen_update(MessageScreenRef screen) {
  return screen && screen->is_dirty;
}

void message_screen_draw(MessageScreenRef screen, DisplayRef display) {
  if (!screen || !display) {
    return;
  }
  screen->is_dirty = false;

  char text[TEXT_BUFFER_SIZE]; // split into lines below
  strlcpy(text, screen->text, sizeof(text));

  int16_t line_height = font_get_height(screen->font) + LINE_GAP;
  int16_t text_height = prv_get_line_count(text) * line_height - LINE_GAP;
  int16_t icon_height = screen->icon == ICON_ID_COUNT ? 0 : icons_get_height(screen->icons) + ICON_GAP;
  int16_t y = (display->height() - icon_height - text_height) / 2;
  if (icon_height > 0) {
    prv_draw_icon(screen, display, y);
    y += icon_height;
  }

  char *rest = text;
  char *line;
  while ((line = strsep(&rest, "\n"))) {
    prv_draw_line(screen, display, line, y);
    y += line_height;
  }
}

void message_screen_deinit(MessageScreenRef screen) {
  if (!screen) {
    return;
  }
  free(screen);
}
