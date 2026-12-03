#pragma once

#include "../base/display.h"
#include "../base/font.h"
#include "../base/icons.h"

typedef struct Block *BlockRef; // opaque: struct is only defined in block.cpp

typedef struct {
  FontRef font;     // not owned, must outlive the block
  IconsRef icons;   // not owned, must outlive the block
  IconId icon;      // the first icon, see block_set_icon
  const char *text; // the first text, see block_set_text; NULL is an empty one
} BlockOptions;

// An icon with one or two lines of text to the right of it, in the app's colours. The icon is centred on the first
// line's capitals, also when there are two lines. Returns NULL without a font or icons, or if allocation fails. Owned
// by the screen that shows it.
BlockRef block_init(BlockOptions options);

// UTF-8, copied, up to 127 bytes; the rest is cut off. "\n" starts the second line; a third one and on aren't drawn.
// Lines aren't wrapped. NULL is an empty text. No-op for a NULL block.
void block_set_text(BlockRef block, const char *text);

// ICON_ID_COUNT draws no icon, but the text stays where it is, in line with other blocks. No-op for a NULL block.
void block_set_icon(BlockRef block, IconId icon);

// Whether the text or the icon has changed since the block was last drawn. False for NULL.
bool block_is_dirty(BlockRef block);

// The size of the icon and the text together, in px. The height depends on how many lines there are, the width on the
// longer one. 0 for NULL.
int16_t block_get_width(BlockRef block);
int16_t block_get_height(BlockRef block);

// Draws all of it with its top left corner at x, y. It doesn't clear what was there: the display has to be cleared to
// BACKGROUND_COLOR (app.h). No-op for a NULL block or display.
void block_draw(BlockRef block, DisplayRef display, int16_t x, int16_t y);

void block_deinit(BlockRef block);
