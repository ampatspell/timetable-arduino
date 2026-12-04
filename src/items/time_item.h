#pragma once

#include "../base/clock.h"
#include "../block/block.h"

typedef struct TimeItem *TimeItemRef; // opaque: struct is only defined in time_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
  ClockRef clock; // the time to show; not owned, must outlive the item; NULL always shows "…"
} TimeItemOptions;

// The main screen's item for the time: owns its block and decides what it shows. Shows "…" until the clock is set.
// Returns NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
TimeItemRef time_item_init(TimeItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef time_item_get_block(TimeItemRef item);

// Call on every loop, also while another screen is shown. Shows the current time. No-op for NULL.
void time_item_update(TimeItemRef item);

void time_item_deinit(TimeItemRef item);
