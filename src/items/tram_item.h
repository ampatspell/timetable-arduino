#pragma once

#include "../block/block.h"

typedef struct TramItem *TramItemRef; // opaque: struct is only defined in tram_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} TramItemOptions;

// The main screen's item for the tram: owns its block and decides what it shows. For now it only has a title. Returns
// NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
TramItemRef tram_item_init(TramItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef tram_item_get_block(TramItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void tram_item_update(TramItemRef item);

void tram_item_deinit(TramItemRef item);
