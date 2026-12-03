#include "placeholder.h"
#include "../app.h" // margin
#include "../base/util.h"
#include "../block/block.h"

#define GAP 16 // px between the blocks

struct Placeholder {
  BlockRef one_line;
  BlockRef two_lines;
};

PlaceholderRef placeholder_init(PlaceholderOptions options) {
  GUARD_OPTIONS(options.font && options.icons, "Placeholder needs a font and icons");
  ALLOC_REF(PlaceholderRef, placeholder);

  placeholder->one_line = block_init(BlockOptions{
      .font = options.font,
      .icons = options.icons,
      .icon = ICON_ID_CLOCK,
      .text = "One line",
  });
  GUARD_INIT(placeholder->one_line, placeholder_deinit, placeholder);

  placeholder->two_lines = block_init(BlockOptions{
      .font = options.font,
      .icons = options.icons,
      .icon = ICON_ID_BUS_STOP,
      .text = "Two lines,\nthis is the second",
  });
  GUARD_INIT(placeholder->two_lines, placeholder_deinit, placeholder);

  return placeholder;
}

void placeholder_draw(PlaceholderRef placeholder, DisplayRef display) {
  if (!placeholder || !display) {
    return;
  }
  int16_t one_line_height = block_get_height(placeholder->one_line);
  int16_t y = (display->height() - one_line_height - GAP - block_get_height(placeholder->two_lines)) / 2;
  block_draw(placeholder->one_line, display, SCREEN_MARGIN, y);
  block_draw(placeholder->two_lines, display, SCREEN_MARGIN, y + one_line_height + GAP);
}

void placeholder_deinit(PlaceholderRef placeholder) {
  if (!placeholder) {
    return;
  }
  block_deinit(placeholder->two_lines);
  block_deinit(placeholder->one_line);
  free(placeholder);
}
