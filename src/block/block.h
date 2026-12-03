#pragma once

#include "../base/context.h"
#include "../base/display.h"
#include "../base/rect.h"

typedef struct Block *BlockRef; // opaque: struct is only defined in block.cpp

// The block was tapped.
typedef void (*BlockHandler)(BlockRef block, void *context);

typedef struct {
  ContextRef ctx;       // for its font and icons; not owned, must outlive the block
  IconId icon;          // the first icon, see block_set_icon
  const char *text;     // the first text, see block_set_text; NULL is an empty one
  BlockHandler handler; // may be NULL
  void *context;        // passed to the handler
} BlockOptions;

// An icon with one or two lines of text to the right of it, in the app's colours. The icon is centred on the first
// line's capitals, also when there are two lines. Returns NULL without a context, or if allocation fails. Owned
// by the screen that shows it, or by an item (src/items) that a screen shows.
BlockRef block_init(BlockOptions options);

// UTF-8, copied, up to 127 bytes; the rest is cut off. "\n" starts the second line; a third one and on aren't drawn.
// Lines aren't wrapped. NULL is an empty text. No-op for a NULL block.
void block_set_text(BlockRef block, const char *text);

// ICON_ID_COUNT draws no icon, but the text stays where it is, in line with other blocks. No-op for a NULL block.
void block_set_icon(BlockRef block, IconId icon);

// Moves the block's top left corner to a point on the screen; 0, 0 at first. No-op for a NULL block.
void block_set_origin(BlockRef block, Point origin);

// Whether the text, the icon or the origin has changed since the block was last drawn. False for NULL.
bool block_is_dirty(BlockRef block);

// Where the block is on the screen: its origin, and the size of the icon and the text together. The height depends on
// how many lines there are, the width on the longer one. All 0 for NULL.
Rect block_get_frame(BlockRef block);

// Draws all of it, in its frame. It doesn't clear what was there: the display has to be cleared to
// BACKGROUND_COLOR (app.h). No-op for a NULL block or display.
void block_draw(BlockRef block, DisplayRef display);

// A tap at a point on the screen: if it's in the block's frame, or up to 8 px outside it as fingers aren't precise,
// calls the handler and returns true. Blocks less than 16 px apart overlap: stop at the first that returns true. False
// for NULL.
bool block_tap(BlockRef block, Point point);

void block_deinit(BlockRef block);
