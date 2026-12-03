#pragma once

#include "../base/display.h"

typedef struct Demo *DemoRef; // opaque: struct is only defined in demo.cpp

typedef struct {
  DisplayRef display; // already set up and cleared to black; not owned, must outlive the demo
} DemoOptions;

// Shows a white number that goes up by one on every update. Draws nothing until demo_draw. Returns NULL without a
// display or if allocation fails. Owned by the app (app.h).
DemoRef demo_init(DemoOptions options);

// Call on every loop: increments the number. No-op for NULL.
void demo_update(DemoRef demo);

// Call on every loop, after demo_update: draws the number over the previous one. No-op for NULL.
void demo_draw(DemoRef demo);

void demo_deinit(DemoRef demo);
