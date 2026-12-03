#include "blocks_screen.h"
#include "../app.h" // margin
#include "../base/util.h"

#define BLOCK_GAP 16 // px between blocks; from 16 on, the areas where they take taps don't overlap (block_tap)

struct BlocksScreen {
  BlockRef blocks[BLOCKS_SCREEN_MAX_BLOCKS]; // the first block_count are set; not owned
  int block_count;
};

// Of all blocks and the gaps between them.
static int16_t prv_get_height(BlocksScreenRef screen) {
  int16_t height = (screen->block_count - 1) * BLOCK_GAP;
  for (int i = 0; i < screen->block_count; i++) {
    height += block_get_frame(screen->blocks[i]).height;
  }
  return height;
}

BlocksScreenRef blocks_screen_init(BlocksScreenOptions options) {
  GUARD_OPTIONS(options.blocks && options.block_count > 0 && options.block_count <= BLOCKS_SCREEN_MAX_BLOCKS,
                "Blocks screen needs 1 to %d blocks", BLOCKS_SCREEN_MAX_BLOCKS);
  for (int i = 0; i < options.block_count; i++) {
    GUARD_OPTIONS(options.blocks[i], "Blocks screen's block %d is NULL", i);
  }
  ALLOC_REF(BlocksScreenRef, screen);
  screen->block_count = options.block_count;
  for (int i = 0; i < options.block_count; i++) {
    screen->blocks[i] = options.blocks[i];
  }
  return screen;
}

bool blocks_screen_update(BlocksScreenRef screen) {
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

void blocks_screen_draw(BlocksScreenRef screen, DisplayRef display) {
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

void blocks_screen_tap(BlocksScreenRef screen, Point point) {
  if (!screen) {
    return;
  }
  for (int i = 0; i < screen->block_count; i++) {
    if (block_tap(screen->blocks[i], point)) {
      return;
    }
  }
}

void blocks_screen_deinit(BlocksScreenRef screen) {
  if (!screen) {
    return;
  }
  free(screen);
}
