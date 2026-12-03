#pragma once

#include "display.h"
#include "generated/icons_24x24.h" // IconId

typedef struct Icons *IconsRef; // opaque: struct is only defined in icons.cpp

typedef struct {
  DisplayRef display; // already set up; not owned, must outlive the icons
} IconsOptions;

typedef struct {
  int16_t x;           // px, left edge
  int16_t y;           // px, top edge
  uint16_t color;      // RGB565
  uint16_t background; // RGB565; fills the rest of the icon's square, and its smooth edges are blended into it
} IconsDrawOptions;

// Draws the antialiased 24x24 px icons (generated/icons_24x24.h), each in one colour. Returns NULL without a display or
// if allocation fails. Owned by the base (base.h).
IconsRef icons_init(IconsOptions options);

// Draws an icon straight to the display; what's outside the display is cut off. It covers its whole square, so it
// replaces another icon without clearing first. Draws nothing for NULL or an id that isn't an icon.
void icons_draw(IconsRef icons, IconId id, IconsDrawOptions options);

// The width and height of every icon, in px. 0 for NULL.
int16_t icons_get_width(IconsRef icons);
int16_t icons_get_height(IconsRef icons);

void icons_deinit(IconsRef icons);
