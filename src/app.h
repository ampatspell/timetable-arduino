#pragma once

#include "base/base.h"

// The app's colours. The base clears the display to the background; text is drawn on it.
#define BACKGROUND_COLOR RGB565(230, 150, 222) // pink; Rgb565::new(28, 37, 27) in the previous app
#define TEXT_COLOR RGB565(255, 255, 255)       // white

#define SCREEN_MARGIN 25 // px, left of what's on a screen, so that it lines up between screens

typedef struct App *AppRef; // opaque: struct is only defined in app.cpp

typedef struct {
  BaseRef base; // its display and context have to be set up already; not owned, must outlive the app
} AppOptions;

// What the device does, on top of the base: owns the screens and switches between them. Starts with the
// message screen, which shows the state of the Wi-Fi connection; a tap anywhere on it slides to the main screen, also
// without a connection. Taps on the main screen do nothing. Draws nothing on the display until app_draw. Returns NULL
// without a base or if allocation fails. Owned by the base (base.h).
AppRef app_init(AppOptions options);

// A tap at a point on the display. Called by the base, before app_update. No-op for NULL.
void app_tap(AppRef app, Point point);

// State and input, no drawing. Called by the base on every loop, before app_draw. No-op for NULL.
void app_update(AppRef app);

// Draws what changed since the last call, if anything. Called by the base on every loop. No-op for NULL.
void app_draw(AppRef app);

void app_deinit(AppRef app);
