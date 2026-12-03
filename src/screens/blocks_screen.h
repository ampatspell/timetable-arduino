#pragma once

#include "../base/display.h"
#include "../base/point.h"
#include "../block/block.h"

#define BLOCKS_SCREEN_MAX_BLOCKS 5 // one-line blocks that fit on the display; with two lines, fewer do

typedef struct BlocksScreen *BlocksScreenRef; // opaque: struct is only defined in blocks_screen.cpp

typedef struct {
  const BlockRef *blocks; // from top to bottom; array copied; blocks not owned, must outlive the screen
  int block_count;        // 1 to BLOCKS_SCREEN_MAX_BLOCKS
} BlocksScreenOptions;

// A screen with a list of blocks (block.h) below each other: at the left margin, centred vertically together. It only
// places, draws and taps them; what they show and what a tap does is up to the items that own them (src/items). It
// doesn't scroll: if they're higher than the display, the list starts at the top and the rest is cut off. Returns NULL
// without blocks, if one of them is NULL, with too many, or if allocation fails. Owned by the
// screen that uses it, like the main screen (main_screen.h), which calls the functions below from its own.
BlocksScreenRef blocks_screen_init(BlocksScreenOptions options);

// For Screen.update: returns whether any block has changed since it was last drawn. False for NULL.
bool blocks_screen_update(BlocksScreenRef screen);

// For Screen.draw: draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL blocks
// screen or display.
void blocks_screen_draw(BlocksScreenRef screen, DisplayRef display);

// For Screen.tap: passes the tap on to the block it's on, see block_tap. No-op for NULL.
void blocks_screen_tap(BlocksScreenRef screen, Point point);

void blocks_screen_deinit(BlocksScreenRef screen);
