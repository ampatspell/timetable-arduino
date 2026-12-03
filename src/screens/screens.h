#pragma once

#include "../base/display.h"
#include "../base/point.h"

typedef struct Screens *ScreensRef; // opaque: struct is only defined in screens.cpp

// One screen: what to call while it's shown. Any handler may be NULL.
typedef struct {
  // State and input, no drawing. Called on every loop while the screen is shown and not sliding. Returns whether the
  // screen has to be drawn again.
  bool (*update)(void *context);
  // Draws the whole screen on a display that's cleared to the background. It's a canvas, not the panel: don't keep it.
  // Called when the screen is about to be shown and after update returned true.
  void (*draw)(DisplayRef display, void *context);
  // A tap at a point on the screen. Called while the screen is shown and not sliding.
  void (*tap)(Point point, void *context);
  void *context; // passed to the handlers; not owned, must outlive the screens module
} Screen;

typedef enum {
  SCREENS_DIRECTION_LEFT,  // the new screen comes in from the right: forward
  SCREENS_DIRECTION_RIGHT, // the new screen comes in from the left: back
} ScreensDirection;

typedef struct {
  DisplayRef display;  // the panel, already set up; not owned, must outlive the screens module
  uint16_t background; // RGB565, every screen is cleared to it before it's drawn
} ScreensOptions;

// Shows one screen at a time, full size, and slides to the next one. Screens are drawn on two canvases in PSRAM and
// copied to the panel from there. Shows nothing until screens_show. Returns NULL without a display or if allocation
// fails. Owned by the app (app.h).
ScreensRef screens_init(ScreensOptions options);

// Slides to a screen, or just shows it if it's the first one. Calls its draw right away, then neither screen's handlers
// until the slide is over. Returns false and does nothing during a slide, or for NULL.
bool screens_show(ScreensRef screens, Screen screen, ScreensDirection direction);

// Passes a tap at a point on the panel on to the shown screen. Taps during a slide are dropped. No-op for NULL.
void screens_tap(ScreensRef screens, Point point);

// Call on every loop: moves the slide on, or updates the shown screen. No-op for NULL.
void screens_update(ScreensRef screens);

// Call on every loop, after screens_update: copies to the panel what changed, if anything. Always the whole panel, so
// it blocks for a frame (about 26 ms at 80 MHz, 39 ms at 40 MHz). No-op for NULL.
void screens_draw(ScreensRef screens);

void screens_deinit(ScreensRef screens);
