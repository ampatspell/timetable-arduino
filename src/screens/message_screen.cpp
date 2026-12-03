#include "message_screen.h"
#include "../app.h" // margin
#include "../base/util.h"
#include "../block/block.h"

struct MessageScreen {
  BlockRef block;
  MessageScreenHandler handler;
  void *context;
};

static void prv_handle_block_tap(BlockRef block, void *context) {
  MessageScreenRef screen = (MessageScreenRef)context;
  if (screen->handler) {
    screen->handler(screen->context);
  }
}

MessageScreenRef message_screen_init(MessageScreenOptions options) {
  GUARD_OPTIONS(options.ctx, "Message screen needs a context");
  ALLOC_REF(MessageScreenRef, screen);
  screen->handler = options.handler;
  screen->context = options.context;

  screen->block = block_init(BlockOptions{
      .ctx = options.ctx,
      .icon = options.icon,
      .text = options.text,
      .handler = prv_handle_block_tap,
      .context = screen,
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
  int16_t y = (display->height() - block_get_frame(screen->block).height) / 2;
  block_set_origin(screen->block, Point{.x = SCREEN_MARGIN, .y = y});
  block_draw(screen->block, display);
}

void message_screen_tap(MessageScreenRef screen, Point point) {
  if (!screen) {
    return;
  }
  block_tap(screen->block, point);
}

void message_screen_deinit(MessageScreenRef screen) {
  if (!screen) {
    return;
  }
  block_deinit(screen->block);
  free(screen);
}
