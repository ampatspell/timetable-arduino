#pragma once

#include "../base/context.h"
#include "../base/display.h"
#include "../base/point.h"

#define MAIN_SCREEN_MAX_ITEMS 5 // one-line blocks that fit on the display; with two lines, fewer do

typedef struct MainScreen *MainScreenRef; // opaque: struct is only defined in main_screen.cpp

// A block was tapped; index is its item's in MainScreenOptions.items.
typedef void (*MainScreenHandler)(int index, void *context);

// What a block shows at first.
typedef struct {
  IconId icon;      // see main_screen_set_icon
  const char *text; // see main_screen_set_text; NULL is an empty one
} MainScreenItem;

typedef struct {
  ContextRef ctx;              // for its font and icons; not owned, must outlive the main screen
  const MainScreenItem *items; // from top to bottom; copied
  int item_count;              // 1 to MAIN_SCREEN_MAX_ITEMS
  MainScreenHandler handler;   // may be NULL
  void *context;               // passed to the handler
} MainScreenOptions;

// A screen with a list of blocks (block.h) below each other: at the left margin, centred vertically together. It
// doesn't scroll: if they're higher than the display, the list starts at the top and the rest is cut off. Returns NULL
// without a context or items, with too many items, or if allocation fails. Owned by the app (app.h), which passes it to
// the screens module (screens.h).
MainScreenRef main_screen_init(MainScreenOptions options);

// Changes a block's text, see block_set_text: one or two lines, separated by "\n" and not wrapped; 22 characters fit on
// each. NULL is an empty text. The other blocks move if the number of lines changes. If the screen is shown, it's drawn
// again after the next main_screen_update. No-op for a NULL main screen or an index that isn't an item's.
void main_screen_set_text(MainScreenRef screen, int index, const char *text);

// Changes a block's icon; ICON_ID_COUNT is none, and the text stays where it is. Drawn again like after
// main_screen_set_text. No-op for a NULL main screen or an index that isn't an item's.
void main_screen_set_icon(MainScreenRef screen, int index, IconId icon);

// For Screen.update: returns whether any block has changed since it was last drawn. False for NULL.
bool main_screen_update(MainScreenRef screen);

// For Screen.draw: draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL main
// screen or display.
void main_screen_draw(MainScreenRef screen, DisplayRef display);

// For Screen.tap: calls the handler if the tap is on a block, see block_tap. No-op for NULL.
void main_screen_tap(MainScreenRef screen, Point point);

void main_screen_deinit(MainScreenRef screen);
