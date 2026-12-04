#pragma once

#include "../block/block.h"

typedef struct MessageItem *MessageItemRef; // opaque: struct is only defined in message_item.cpp

typedef struct {
  ContextRef ctx; // for its block; not owned, must outlive the item
} MessageItemOptions;

// The main screen's item for the message: owns its block, a short greeting. Returns NULL without a context or if
// allocation fails. Owned by the main screen (main_screen.h).
MessageItemRef message_item_init(MessageItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef message_item_get_block(MessageItemRef item);

void message_item_deinit(MessageItemRef item);
