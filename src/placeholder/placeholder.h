#pragma once

#include "../base/display.h"
#include "../base/font.h"
#include "../base/icons.h"

typedef struct Placeholder *PlaceholderRef; // opaque: struct is only defined in placeholder.cpp

typedef struct {
  FontRef font;   // not owned, must outlive the placeholder
  IconsRef icons; // not owned, must outlive the placeholder
} PlaceholderOptions;

// Stands in for a screen that isn't there yet: two blocks (block.h) that never change, one with a single line of text
// and one with two. Returns NULL without a font or icons, or if allocation fails. Owned by the app (app.h).
PlaceholderRef placeholder_init(PlaceholderOptions options);

// Draws all of it, on a display that's cleared to BACKGROUND_COLOR (app.h). No-op for a NULL placeholder or display.
void placeholder_draw(PlaceholderRef placeholder, DisplayRef display);

void placeholder_deinit(PlaceholderRef placeholder);
