#pragma once

#include "../base/display.h"
#include "../base/font.h"
#include "../base/icons.h"

typedef struct Demo *DemoRef; // opaque: struct is only defined in demo.cpp

typedef struct {
  DisplayRef display; // already set up and cleared to BACKGROUND_COLOR (app.h); not owned, must outlive the demo
  FontRef font;       // draws the text; not owned, must outlive the demo
  IconsRef icons;     // draws the sun; not owned, must outlive the demo
} DemoOptions;

// Shows a sun, a greeting and below them a number that goes up by one on every update, in the app's colours. Draws
// nothing until demo_draw. Returns NULL without a display, font or icons, or if allocation fails. Owned by the app
// (app.h).
DemoRef demo_init(DemoOptions options);

// Call on every loop: increments the number. No-op for NULL.
void demo_update(DemoRef demo);

// Call on every loop, after demo_update: draws the number over the previous one, and the first time the sun and the
// greeting too. No-op for NULL.
void demo_draw(DemoRef demo);

void demo_deinit(DemoRef demo);
