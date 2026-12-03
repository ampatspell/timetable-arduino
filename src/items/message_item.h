#pragma once

#include "../block/block.h"

typedef struct MessageItem *MessageItemRef; // opaque: struct is only defined in message_item.cpp

// The item was tapped.
typedef void (*MessageItemHandler)(void *context);

typedef struct {
  ContextRef ctx;             // for its block; not owned, must outlive the item
  MessageItemHandler handler; // may be NULL
  void *context;              // passed to the handler
} MessageItemOptions;

// The main screen's item for the message: owns its block, a short greeting; a tap on it calls the handler, to open the
// message. Returns NULL without a context or if allocation fails. Owned by the app (app.h), which
// passes its block to the main screen (main_screen.h).
MessageItemRef message_item_init(MessageItemOptions options);

// To show on a screen. Owned by the item. NULL for NULL.
BlockRef message_item_get_block(MessageItemRef item);

void message_item_deinit(MessageItemRef item);
