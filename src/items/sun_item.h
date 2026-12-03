#pragma once

#include "../block/block.h"

typedef struct SunItem *SunItemRef; // opaque: struct is only defined in sun_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} SunItemOptions;

// The main screen's item for sunrise and sunset: owns its block and decides what it shows and what a tap does. For now
// it only has a title, and taps are logged. Returns NULL without a context or if allocation fails. Owned by the app
// (app.h), which passes its block to the main screen (main_screen.h).
SunItemRef sun_item_init(SunItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef sun_item_get_block(SunItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void sun_item_update(SunItemRef item);

void sun_item_deinit(SunItemRef item);
