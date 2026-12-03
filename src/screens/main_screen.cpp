#include "main_screen.h"
#include "../app.h" // margin
#include "../base/util.h"
#include "../block/block.h"

#define BLOCK_GAP 16 // px between blocks; from 16 on, the areas where they take taps don't overlap (block_tap)

struct MainScreen {
  BlockRef blocks[MAIN_SCREEN_MAX_ITEMS]; // the first block_count are set
  int block_count;
  MainScreenHandler handler;
  void *context;
};

static void prv_handle_block_tap(BlockRef block, void *context) {
  MainScreenRef screen = (MainScreenRef)context;
  if (!screen->handler) {
    return;
  }
  for (int i = 0; i < screen->block_count; i++) {
    if (screen->blocks[i] == block) {
      screen->handler(i, screen->context);
      return;
    }
  }
}

static BlockRef prv_get_block(MainScreenRef screen, int index) {
  return screen && index >= 0 && index < screen->block_count ? screen->blocks[index] : NULL;
}

// Of all blocks and the gaps between them.
static int16_t prv_get_height(MainScreenRef screen) {
  int16_t height = (screen->block_count - 1) * BLOCK_GAP;
  for (int i = 0; i < screen->block_count; i++) {
    height += block_get_frame(screen->blocks[i]).height;
  }
  return height;
}

MainScreenRef main_screen_init(MainScreenOptions options) {
  GUARD_OPTIONS(options.ctx, "Main screen needs a context");
  GUARD_OPTIONS(options.items && options.item_count > 0 && options.item_count <= MAIN_SCREEN_MAX_ITEMS,
                "Main screen needs 1 to %d items", MAIN_SCREEN_MAX_ITEMS);
  ALLOC_REF(MainScreenRef, screen);
  screen->handler = options.handler;
  screen->context = options.context;

  for (int i = 0; i < options.item_count; i++) {
    screen->blocks[i] = block_init(BlockOptions{
        .ctx = options.ctx,
        .icon = options.items[i].icon,
        .text = options.items[i].text,
        .handler = prv_handle_block_tap,
        .context = screen,
    });
    GUARD_INIT(screen->blocks[i], main_screen_deinit, screen);
    screen->block_count++;
  }

  return screen;
}

void main_screen_set_text(MainScreenRef screen, int index, const char *text) {
  block_set_text(prv_get_block(screen, index), text);
}

void main_screen_set_icon(MainScreenRef screen, int index, IconId icon) {
  block_set_icon(prv_get_block(screen, index), icon);
}

bool main_screen_update(MainScreenRef screen) {
  if (!screen) {
    return false;
  }
  for (int i = 0; i < screen->block_count; i++) {
    if (block_is_dirty(screen->blocks[i])) {
      return true;
    }
  }
  return false;
}

void main_screen_draw(MainScreenRef screen, DisplayRef display) {
  if (!screen || !display) {
    return;
  }
  int16_t y = MAX((display->height() - prv_get_height(screen)) / 2, 0);
  for (int i = 0; i < screen->block_count; i++) {
    BlockRef block = screen->blocks[i];
    block_set_origin(block, Point{.x = SCREEN_MARGIN, .y = y});
    block_draw(block, display);
    y += block_get_frame(block).height + BLOCK_GAP;
  }
}

void main_screen_tap(MainScreenRef screen, Point point) {
  if (!screen) {
    return;
  }
  for (int i = 0; i < screen->block_count; i++) {
    if (block_tap(screen->blocks[i], point)) {
      return;
    }
  }
}

void main_screen_deinit(MainScreenRef screen) {
  if (!screen) {
    return;
  }
  for (int i = screen->block_count - 1; i >= 0; i--) {
    block_deinit(screen->blocks[i]);
  }
  free(screen);
}
