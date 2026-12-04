#pragma once

#include "../block/block.h"

typedef struct UvIndexItem *UvIndexItemRef; // opaque: struct is only defined in uv_index_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} UvIndexItemOptions;

// The main screen's item for the UV index: owns its block and decides what it shows. Shows "…" until it's set.
// Returns NULL without a context or if allocation fails. Owned by the main screen (main_screen.h).
UvIndexItemRef uv_index_item_init(UvIndexItemOptions options);

// The UV index, as it's shown. NULL is empty. No-op for a NULL item.
void uv_index_item_set_text(UvIndexItemRef item, const char *text);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef uv_index_item_get_block(UvIndexItemRef item);

// Call on every loop, also while another screen is shown. Does nothing yet. No-op for NULL.
void uv_index_item_update(UvIndexItemRef item);

void uv_index_item_deinit(UvIndexItemRef item);
