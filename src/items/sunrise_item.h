#pragma once

#include "../block/block.h"

typedef struct SunriseItem *SunriseItemRef; // opaque: struct is only defined in sunrise_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} SunriseItemOptions;

// The main screen's item for the sunrise: owns its block and decides what it shows. Shows "…" until it's set.
// Returns NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
SunriseItemRef sunrise_item_init(SunriseItemOptions options);

// The time of the sunrise, as it's shown. NULL is empty. No-op for a NULL item.
void sunrise_item_set_text(SunriseItemRef item, const char *text);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef sunrise_item_get_block(SunriseItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void sunrise_item_update(SunriseItemRef item);

void sunrise_item_deinit(SunriseItemRef item);
