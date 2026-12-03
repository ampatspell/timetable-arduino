#pragma once

#include "../base/display.h"
#include "../base/font.h"

typedef struct Placeholder *PlaceholderRef; // opaque: struct is only defined in placeholder.cpp

typedef struct {
  FontRef font;      // not owned, must outlive the placeholder
  const char *title; // UTF-8, one line; not copied, must outlive the placeholder
  const char *text;  // the same, shown below the title
} PlaceholderOptions;

// Stands in for a screen that isn't there yet: two centred lines of text that never change, in the app's colours.
// Returns NULL without a font, title or text, or if allocation fails. Owned by the app (app.h).
PlaceholderRef placeholder_init(PlaceholderOptions options);

// Draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL placeholder or display.
void placeholder_draw(PlaceholderRef placeholder, DisplayRef display);

void placeholder_deinit(PlaceholderRef placeholder);
