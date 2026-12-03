#pragma once

#include "../base/context.h"
#include "../base/display.h"
#include "../base/point.h"

typedef struct MainScreen *MainScreenRef; // opaque: struct is only defined in main_screen.cpp

// The message item was tapped.
typedef void (*MainScreenMessageHandler)(void *context);

typedef struct {
  ContextRef ctx;                           // for its items; not owned, must outlive the main screen
  MainScreenMessageHandler message_handler; // may be NULL
  void *context;                            // passed to the handler
} MainScreenOptions;

// The screen the app starts with: owns the items (src/items), from top to bottom the message, buses, weather and sun,
// and a blocks screen (blocks_screen.h) that lays out their blocks. What an item shows and what a tap on it does is up
// to the item; if a tap has to switch screens, the main screen calls a handler. Returns NULL without a context or if
// allocation fails. Owned by the app (app.h), which passes it to the screens module (screens.h).
MainScreenRef main_screen_init(MainScreenOptions options);

// Updates the items. Call on every loop, also while another screen is shown, and before screens_update, to draw what
// they changed. No-op for NULL.
void main_screen_update_items(MainScreenRef screen);

// For Screen.update: returns whether any item's block has changed since it was last drawn. Doesn't update the items,
// see main_screen_update_items. False for NULL.
bool main_screen_update(MainScreenRef screen);

// For Screen.draw: draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL main
// screen or display.
void main_screen_draw(MainScreenRef screen, DisplayRef display);

// For Screen.tap: passes the tap on to the item it's on, see block_tap. No-op for NULL.
void main_screen_tap(MainScreenRef screen, Point point);

void main_screen_deinit(MainScreenRef screen);
