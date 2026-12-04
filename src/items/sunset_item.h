#pragma once

#include "../block/block.h"

typedef struct SunsetItem *SunsetItemRef; // opaque: struct is only defined in sunset_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} SunsetItemOptions;

// The main screen's item for the sunset: owns its block and decides what it shows. For now it only has a title. Returns
// NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
SunsetItemRef sunset_item_init(SunsetItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef sunset_item_get_block(SunsetItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void sunset_item_update(SunsetItemRef item);

void sunset_item_deinit(SunsetItemRef item);
