#pragma once

#include "../base/clock.h"
#include "../base/context.h"
#include "../base/display.h"
#include "../base/http.h"
#include "../base/wifi.h"

typedef struct MainScreen *MainScreenRef; // opaque: struct is only defined in main_screen.cpp

typedef struct {
  ContextRef ctx; // for its items; not owned, must outlive the main screen
  ClockRef clock; // for the time item; not owned, must outlive the main screen; NULL is never up to date
  HttpRef http;   // for the API; not owned, must outlive the main screen
  WifiRef wifi;   // for the API; not owned, must outlive the main screen; NULL leaves the items without data
} MainScreenOptions;

// The screen after the message screen: owns the items (src/items), from top to bottom the message, time, weather,
// UV index, sunrise, sunset and tram, and a blocks screen (blocks_screen.h) that lays out their blocks. Also
// owns the API (api.h) and passes its data on to the items. How an item shows it is up to the item.
// Returns NULL without a context or http, or if allocation fails. Owned by the app (app.h), which passes it to the
// screens module (screens.h).
MainScreenRef main_screen_init(MainScreenOptions options);

// Updates the API and the items. Call on every loop, also while another screen is shown, and before screens_update, to
// draw what they changed. No-op for NULL.
void main_screen_update_items(MainScreenRef screen);

// Whether the clock is set and the other items have their latest data, see api_is_up_to_date (api.h): it's also false
// for a moment during every request. False for NULL.
bool main_screen_is_up_to_date(MainScreenRef screen);

// Whether requesting data for any item failed the last time, see api_has_failed (api.h). False for NULL.
bool main_screen_has_failed(MainScreenRef screen);

// For Screen.update: returns whether any item's block has changed since it was last drawn. Doesn't update the items,
// see main_screen_update_items. False for NULL.
bool main_screen_update(MainScreenRef screen);

// For Screen.draw: draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL main
// screen or display.
void main_screen_draw(MainScreenRef screen, DisplayRef display);

void main_screen_deinit(MainScreenRef screen);
