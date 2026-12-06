#pragma once

#include "display.h"
#include "generated/icons_24x24.h" // IconId
#include "point.h"

typedef struct Icons *IconsRef; // opaque: struct is only defined in icons.cpp

typedef struct {
  DisplayRef display;  // what to draw on: the panel or a canvas (canvas.h)
  Point origin;        // the top left corner
  uint16_t color;      // RGB565
  uint16_t background; // RGB565; fills the rest of the icon's square, and its smooth edges are blended into it
} IconsDrawOptions;

// Draws the antialiased 24x24 px icons (generated/icons_24x24.h), each in one colour. Returns NULL if
// allocation fails. Owned by the context (context.h).
IconsRef icons_init(void);

// Draws an icon straight to options.display; what's outside the display is cut off. It covers its whole square, so it
// replaces another icon without clearing first. Draws nothing for NULL, without a display or for an id that isn't an
// icon.
void icons_draw(IconsRef icons, IconId id, IconsDrawOptions options);

// The icon with a name like "bus-stop", for ICON_ID_BUS_STOP. ICON_ID_COUNT, which draws nothing, if there's no such
// icon, and for NULL.
IconId icons_get_id(IconsRef icons, const char *name);

// An icon's pixels, one byte each, how much the icon covers it: 0 to 255. Row by row from the top left, width * height
// bytes; don't free them. For drawing it somewhere else than on a display, like the macOS status bar. NULL for NULL and
// for an id that isn't an icon.
const uint8_t *icons_get_coverage(IconsRef icons, IconId id);

// The width and height of every icon, in px. 0 for NULL.
int16_t icons_get_width(IconsRef icons);
int16_t icons_get_height(IconsRef icons);

void icons_deinit(IconsRef icons);
