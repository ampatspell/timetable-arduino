#include "message_screen.h"
#include "../app.h" // margin
#include "../base/util.h"
#include "../block/block.h"

struct MessageScreen {
  BlockRef block;
};

MessageScreenRef message_screen_init(MessageScreenOptions options) {
  GUARD_OPTIONS(options.font && options.icons, "Message screen needs a font and icons");
  ALLOC_REF(MessageScreenRef, screen);

  screen->block = block_init(BlockOptions{
      .font = options.font,
      .icons = options.icons,
      .icon = options.icon,
      .text = options.text,
  });
  GUARD_INIT(screen->block, message_screen_deinit, screen);

  return screen;
}

void message_screen_set_text(MessageScreenRef screen, const char *text) {
  if (!screen) {
    return;
  }
  block_set_text(screen->block, text);
}

void message_screen_set_icon(MessageScreenRef screen, IconId icon) {
  if (!screen) {
    return;
  }
  block_set_icon(screen->block, icon);
}

bool message_screen_update(MessageScreenRef screen) {
  return screen && block_is_dirty(screen->block);
}

void message_screen_draw(MessageScreenRef screen, DisplayRef display) {
  if (!screen || !display) {
    return;
  }
  int16_t y = (display->height() - block_get_height(screen->block)) / 2;
  block_draw(screen->block, display, SCREEN_MARGIN, y);
}

void message_screen_deinit(MessageScreenRef screen) {
  if (!screen) {
    return;
  }
  block_deinit(screen->block);
  free(screen);
}
