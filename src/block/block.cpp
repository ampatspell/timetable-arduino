#include "block.h"
#include "../app.h" // colours
#include "../base/util.h"

#define TEXT_BUFFER_SIZE 128 // bytes, with the end of the string
#define MAX_LINES 2
#define ICON_GAP 8       // px between the icon and the text
#define LINE_GAP 2       // px between the lines
#define ICON_BASELINE 19 // px from the icon's top to the first line's baseline: centres its capitals on the icon

struct Block {
  FontRef font;   // not owned
  IconsRef icons; // not owned
  IconId icon;
  char lines[MAX_LINES][TEXT_BUFFER_SIZE];
  int line_count; // 1 or 2
  char text[TEXT_BUFFER_SIZE];
  bool is_dirty;
};

// Splits the text into lines.
static void prv_update_lines(BlockRef block) {
  char text[TEXT_BUFFER_SIZE];
  strlcpy(text, block->text, sizeof(text));
  char *rest = text;
  char *line;
  block->line_count = 0;
  while (block->line_count < MAX_LINES && (line = strsep(&rest, "\n"))) {
    strlcpy(block->lines[block->line_count], line, sizeof(block->lines[0]));
    block->line_count++;
  }
}

// From the icon's top to the first line's.
static int16_t prv_get_text_y(BlockRef block) {
  return ICON_BASELINE - font_get_baseline(block->font);
}

static int16_t prv_get_text_x(BlockRef block) {
  return icons_get_width(block->icons) + ICON_GAP;
}

BlockRef block_init(BlockOptions options) {
  GUARD_OPTIONS(options.font && options.icons, "Block needs a font and icons");
  ALLOC_REF(BlockRef, block);
  block->font = options.font;
  block->icons = options.icons;
  block->icon = options.icon;
  strlcpy(block->text, options.text ? options.text : "", sizeof(block->text));
  prv_update_lines(block);
  block->is_dirty = true;
  return block;
}

void block_set_text(BlockRef block, const char *text) {
  if (!block) {
    return;
  }
  char copy[TEXT_BUFFER_SIZE]; // cut off like the current one, to compare them
  strlcpy(copy, text ? text : "", sizeof(copy));
  if (strcmp(copy, block->text) == 0) {
    return;
  }
  strlcpy(block->text, copy, sizeof(block->text));
  prv_update_lines(block);
  block->is_dirty = true;
}

void block_set_icon(BlockRef block, IconId icon) {
  if (!block || block->icon == icon) {
    return;
  }
  block->icon = icon;
  block->is_dirty = true;
}

bool block_is_dirty(BlockRef block) {
  return block && block->is_dirty;
}

int16_t block_get_width(BlockRef block) {
  if (!block) {
    return 0;
  }
  int16_t text_width = 0;
  for (int i = 0; i < block->line_count; i++) {
    int16_t line_width = font_get_text_width(block->font, block->lines[i]);
    text_width = MAX(text_width, line_width);
  }
  return prv_get_text_x(block) + text_width;
}

int16_t block_get_height(BlockRef block) {
  if (!block) {
    return 0;
  }
  return prv_get_text_y(block) + block->line_count * (font_get_height(block->font) + LINE_GAP) - LINE_GAP;
}

void block_draw(BlockRef block, DisplayRef display, int16_t x, int16_t y) {
  if (!block || !display) {
    return;
  }
  block->is_dirty = false;
  icons_draw(block->icons, block->icon,
             IconsDrawOptions{
                 .display = display,
                 .x = x,
                 .y = y,
                 .color = TEXT_COLOR,
                 .background = BACKGROUND_COLOR,
             });
  int16_t line_y = y + prv_get_text_y(block);
  for (int i = 0; i < block->line_count; i++) {
    font_draw_text(block->font, block->lines[i],
                   FontTextOptions{
                       .display = display,
                       .x = (int16_t)(x + prv_get_text_x(block)),
                       .y = line_y,
                       .color = TEXT_COLOR,
                       .background = BACKGROUND_COLOR,
                   });
    line_y += font_get_height(block->font) + LINE_GAP;
  }
}

void block_deinit(BlockRef block) {
  if (!block) {
    return;
  }
  free(block);
}
