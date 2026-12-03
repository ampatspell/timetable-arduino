#pragma once

#include "../base/display.h"

typedef struct Demo *DemoRef; // opaque: struct is only defined in demo.cpp

typedef struct {
  DisplayRef display; // already set up and cleared; not owned, must outlive the demo
} DemoOptions;

// Writes "Hello World!" in red at the top left, then after 5 s once a second at a random place, colour and size, over
// what's already there. Draws nothing until demo_draw. Returns NULL without a display or if allocation fails. Owned by
// the app (app.h).
DemoRef demo_init(DemoOptions options);

// Call on every loop: checks if it's time for the next text. No-op for NULL.
void demo_update(DemoRef demo);

// Call on every loop; draws only when there's a new text. No-op for NULL.
void demo_draw(DemoRef demo);

void demo_deinit(DemoRef demo);
