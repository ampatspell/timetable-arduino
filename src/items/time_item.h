#pragma once

#include "../block/block.h"

typedef struct TimeItem *TimeItemRef; // opaque: struct is only defined in time_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} TimeItemOptions;

// The main screen's item for the time: owns its block and decides what it shows. Shows "…" until it's set. Returns
// NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
TimeItemRef time_item_init(TimeItemOptions options);

// Sets the clock, which then runs by itself from time_item_update. Set it at least every 49 days, when millis() starts
// over. No-op for a NULL item.
void time_item_set_time(TimeItemRef item, int hours, int minutes, int seconds);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef time_item_get_block(TimeItemRef item);

// Call on every loop, also while another screen is shown. Shows the current time. No-op for NULL.
void time_item_update(TimeItemRef item);

void time_item_deinit(TimeItemRef item);
