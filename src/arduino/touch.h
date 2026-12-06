#pragma once

#include "../base/point.h"
#include <Arduino_GFX_Library.h>

typedef struct Touch *TouchRef; // opaque: struct is only defined in touch.cpp

// A tap at a point on the panel, rotated like the panel.
typedef void (*TouchHandler)(Point point, void *context);

typedef struct {
  Arduino_GFX *gfx; // the panel, already set up, for its size and rotation; not owned, must outlive the touch module
  TouchHandler handler; // may be NULL
  void *context;        // passed to the handler
} TouchOptions;

// The touch controller (CST816T), on the I2C bus, which it starts. Reports taps: the handler runs from touch_update
// when the finger is lifted, however long it was down, with where it was put down. It doesn't run if the finger moved
// more than a little, like in a swipe. Create only one. Takes about 60 ms. Returns NULL without the panel, if the
// controller doesn't answer or if allocation fails. On the board only. Owned by the base (src/arduino/base.cpp).
TouchRef touch_init(TouchOptions options);

// Call on every loop. No-op for NULL.
void touch_update(TouchRef touch);

void touch_deinit(TouchRef touch);
