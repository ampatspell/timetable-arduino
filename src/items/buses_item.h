#pragma once

#include "../block/block.h"

typedef struct BusesItem *BusesItemRef; // opaque: struct is only defined in buses_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} BusesItemOptions;

// The main screen's item for the buses: owns its block and decides what it shows and what a tap does. For now it only
// has a title, and taps are logged. Returns NULL without a context or if allocation fails. Owned by the app (app.h),
// which passes its block to the main screen (main_screen.h).
BusesItemRef buses_item_init(BusesItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef buses_item_get_block(BusesItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void buses_item_update(BusesItemRef item);

void buses_item_deinit(BusesItemRef item);
